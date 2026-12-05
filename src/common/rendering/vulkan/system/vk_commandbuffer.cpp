/*
** vk_commandbuffer.cpp
**
** Vulkan backend
**
**---------------------------------------------------------------------------
**
** Copyright 2017-2025 GZDoom Maintainers and Contributors
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
** Copyright 2016-2020 Magnus Norddahl
**
** SPDX-License-Identifier: Zlib
**
**---------------------------------------------------------------------------
**
*/

#include "vk_commandbuffer.h"
#include "vk_renderdevice.h"
#include "zvulkan/vulkanswapchain.h"
#include "zvulkan/vulkanbuilders.h"
#include "vulkan/textures/vk_framebuffer.h"
#include "vulkan/renderer/vk_renderstate.h"
#include "vulkan/renderer/vk_postprocess.h"
#include "vulkan/renderer/vk_descriptorset.h"	// REMAROTH: RefreshFixedSetAfterWait
#include "hw_clock.h"
#include "hw_perflog.h"	// RS FORK -- r_perflog: UpdateGpuStats feeds it
#include "v_video.h"
#include "doomtype.h" // Printf
#include "i_time.h"		// RS FORK -- I_nsTime, for the polled fence wait below
#include <thread>
#include <chrono>

extern int rendered_commandbuffers;
int current_rendered_commandbuffers;

extern bool gpuStatActive;
extern bool keepGpuStatActive;
extern FString gpuStatOutput;

#include "c_cvars.h"

// RS FORK -- HOW LONG ANY GPU FENCE MAY BE WAITED ON.
//
// Every wait in this file was UINT64_MAX -- wait forever. A fence that never
// signals then froze the main thread with no error, no dump and nothing in the
// log: the long-parked "crash on death / respawn / level change", which is a
// HANG and is this. Five seconds is far beyond any legitimate frame; a GPU that
// has not finished in five seconds is never going to.
//
// One constant so the two waits cannot drift apart, and so raising it is one edit.
static const uint64_t kFenceWaitNs = 5ull * 1000ull * 1000ull * 1000ull;	// 5 s

// RS FORK -- WAIT ON FENCES WITHOUT HANDING CONTROL TO THE DRIVER.
//
// vkWaitForFences TAKES A TIMEOUT AND DOES NOT ALWAYS HONOUR IT. Captured live off
// a hung process: the driver sits in WaitForMultipleObjects on a kernel event with
// no deadline of its own, so a finite timeout handed to Vulkan never comes back.
//
// THIS IS NOT A GUESS. Bounding the Vulkan call was tried first, and the respawn
// hang reproduced with the timeout in place and no message printed -- the driver
// swallowed the deadline. That negative result is what produced this function.
//
// So POLL. vkGetFenceStatus never blocks, so the deadline is OURS. It costs one
// call per fence per millisecond while stalled and nothing on a healthy frame,
// because the first poll succeeds.
//
// outWhy names WHICH failure happened: a LOST DEVICE reads very differently from
// work that simply never finished, and a log that cannot tell them apart sends
// the next person down the wrong path.
// ============================================================================
// RS FORK -- THE SUBMIT JOURNAL: what was handed to the GPU, and what came back.
//
// THE BUG THIS EXISTS FOR: after a level reset the renderer can wait on a submit
// fence that never signals. The wait is now bounded, so the game degrades instead
// of freezing -- but bounding it says only THAT one never came back, never WHICH
// submit it was or what was in it. A stack cannot tell you either: it only shows
// that we are sleeping in the poll.
//
// So every submit records itself, and every completion records itself, and when a
// wait gives up the whole recent history is written out. The orphan is then the
// entry with no completion.
//
// WRITTEN STRAIGHT TO A FILE AND FLUSHED, NOT THROUGH Printf. This is the second
// thing that cost time: the harness kills a stuck process, and buffered console
// output dies with it -- diagnostics fired and never reached disk, which reads
// exactly like diagnostics that never fired. A file closed on the spot survives a
// kill.
// ============================================================================
struct RS_SubmitRecord
{
	uint64_t serial = 0;		// submit number since startup, never reused
	int      slot = -1;			// the fence slot it occupies
	uint64_t atMs = 0;			// WHEN, in real milliseconds. gametic is game code and this file is
								// common/ -- but a gap in this column still shows a stall or a reset.
	uint32_t buffers = 0;		// how many command buffers went in
	bool     finish = false;	// this submit ends a frame (it presents)
	bool     lastsubmit = false;
	bool     uploadOnly = false;
	bool     presented = false;	// it waited on the swapchain image
	bool     completed = false;	// its fence was later seen signalled
};

static const int RS_JOURNAL_SIZE = 64;
static RS_SubmitRecord RS_Journal[RS_JOURNAL_SIZE];
static uint64_t RS_JournalNext = 0;
static uint64_t RS_SubmitSerial = 0;

static void RS_JournalSubmit(int slot, uint32_t buffers, bool finish, bool lastsubmit, bool uploadOnly, bool presented)
{
	RS_SubmitRecord &r = RS_Journal[RS_JournalNext % RS_JOURNAL_SIZE];
	r = RS_SubmitRecord();
	r.serial = ++RS_SubmitSerial;
	r.slot = slot;
	r.atMs = I_msTime();
	r.buffers = buffers;
	r.finish = finish;
	r.lastsubmit = lastsubmit;
	r.uploadOnly = uploadOnly;
	r.presented = presented;
	RS_JournalNext++;
}

// Mark every journal entry on this slot as completed. A slot is reused, so only the
// MOST RECENT entry for it is the one that just finished -- older ones on the same
// slot were completed earlier and are already marked.
static void RS_JournalCompleted(int slot)
{
	for (int back = 1; back <= RS_JOURNAL_SIZE; back++)
	{
		if (RS_JournalNext < (uint64_t)back) break;
		RS_SubmitRecord &r = RS_Journal[(RS_JournalNext - back) % RS_JOURNAL_SIZE];
		if (r.slot == slot) { r.completed = true; return; }
	}
}

// Dump it. Called once per stall, from whichever wait gave up.
static void RS_JournalDump(const char *where, int slot, uint32_t stillWaiting, uint32_t count)
{
	FILE *f = fopen("gpu_stall.txt", "at");
	if (f == nullptr) return;
	fprintf(f, "\n==== GPU STALL at %s, t=%llu ms ====\n", where, (unsigned long long)I_msTime());
	fprintf(f, "waited on %u fence(s); still unsignalled mask 0x%X", count, stillWaiting);
	if (slot >= 0) fprintf(f, " (recycle slot %d)", slot);
	fprintf(f, "\n\nthe last %d submits, newest first:\n", RS_JOURNAL_SIZE);
	fprintf(f, "  %-8s %-5s %-8s %-4s %-7s %-5s %-7s %-6s %s\n",
		"serial", "slot", "at ms", "bufs", "finish", "last", "upload", "presnt", "COMPLETED");
	for (int back = 1; back <= RS_JOURNAL_SIZE; back++)
	{
		if (RS_JournalNext < (uint64_t)back) break;
		const RS_SubmitRecord &r = RS_Journal[(RS_JournalNext - back) % RS_JOURNAL_SIZE];
		if (r.serial == 0) continue;
		fprintf(f, "  %-8llu %-5d %-8d %-4u %-7s %-5s %-7s %-6s %s\n",
			(unsigned long long)r.serial, r.slot, (unsigned long long)r.atMs, r.buffers,
			r.finish ? "yes" : "-", r.lastsubmit ? "yes" : "-",
			r.uploadOnly ? "yes" : "-", r.presented ? "yes" : "-",
			r.completed ? "done" : ">>> NEVER COMPLETED <<<");
	}
	fprintf(f, "\nTHE ORPHAN IS THE OLDEST ENTRY MARKED NEVER COMPLETED.\n"
		"Its timestamp says whether it straddles a stall or a reset; finish/presnt say whether it was\n"
		"a presenting frame; upload says whether it was a transfer-only submit.\n");
	fclose(f);		// closed on the spot: a killed process must not lose this
}

// The unsignalled mask from the most recent give-up, so the journal dump can name the slots.
static uint32_t RS_LastStillWaiting = 0;

static bool RS_WaitFencesPolled(VulkanDevice* device, uint32_t count, const VkFence* fences, uint64_t timeoutNs, const char*& outWhy)
{
	outWhy = nullptr;
	// WHICH fences were still unsignalled when we gave up, as a bitmask. A STACK CANNOT ANSWER
	// THIS -- it only says we are sleeping inside the poll. The index is the whole question when
	// a submit is orphaned across a level reset, and this is the only place that knows it.
	uint32_t stillWaiting = 0;
	const uint64_t deadline = I_nsTime() + timeoutNs;
	for (;;)
	{
		uint32_t signalled = 0;
		stillWaiting = 0;
		for (uint32_t i = 0; i < count; i++)
		{
			VkResult st = vkGetFenceStatus(device->device, fences[i]);
			if (st == VK_SUCCESS) { signalled++; continue; }
			if (st == VK_NOT_READY) { stillWaiting |= (1u << i); continue; }
			outWhy = (st == VK_ERROR_DEVICE_LOST) ? "the device was LOST" : "a fence query failed";
			return false;
		}
		if (signalled == count) return true;
		if (I_nsTime() >= deadline)
		{
			// Name the actual fences, once, the first few times. "A fence did not signal" sends
			// the next person looking at all of them; "slot 2 of 3" sends them at one submit.
			static int named = 0;
			if (++named <= 4)
			{
				FString which;
				for (uint32_t i = 0; i < count; i++)
					if (stillWaiting & (1u << i)) which.AppendFormat("%s%u", which.IsEmpty() ? "" : ", ", i);
				Printf(TEXTCOLOR_RED "  unsignalled fence slot(s): %s  (of %u)\n",
					which.IsEmpty() ? "none -- they signalled between the last poll and the deadline" : which.GetChars(), count);
			}
			RS_LastStillWaiting = stillWaiting;
			outWhy = "they never signalled";
			return false;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

// RS FORK -- GPU CHECKPOINTS (vk_gpu_checkpoints, defined in vk_renderdevice.cpp).
//
// Every PushGroup/PopGroup -- the names the renderer already gives its passes
// for "stat gpu" -- also drops a marker into the command stream. After a device
// loss the driver reports the last marker each queue STARTED and the last it
// FINISHED (VulkanDevice::DescribeDeviceLoss), which brackets the work that
// killed it.
EXTERN_CVAR(Bool, vk_gpu_checkpoints)

// A marker is read back AFTER the device is lost, possibly frames after it was
// recorded, so it has to be a pointer that is still valid then. Labels are
// interned for the life of the program. Pass names are a small fixed set; the
// cap only means a caller that ever built names dynamically would cost a wrong
// label, never unbounded memory.
static const char* InternCheckpointLabel(const char* prefix, const FString& name)
{
	static std::set<std::string> labels;
	std::string s = std::string(prefix) + name.GetChars();
	auto found = labels.find(s);
	if (found != labels.end())
		return found->c_str();
	if (labels.size() >= 1024)
		return "(checkpoint label table full)";
	return labels.insert(std::move(s)).first->c_str();
}

static const char* LastGroup = "(no render pass opened yet)";

const char* VkCommandBufferManager::LastGroupLabel()
{
	return LastGroup;
}

void VkCommandBufferManager::GpuCheckpoint(const char* label)
{
	// Decided once, on first use, from what the device was actually created
	// with -- the cvar alone only asks.
	if (mCheckpoints < 0)
	{
		mCheckpoints = (vk_gpu_checkpoints
			&& fb->device->SupportsExtension(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME)
			&& vkCmdSetCheckpointNV != nullptr) ? 1 : 0;
	}
	if (mCheckpoints == 0)
		return;
	vkCmdSetCheckpointNV(GetDrawCommands()->buffer, label);
}

VkCommandBufferManager::VkCommandBufferManager(VulkanRenderDevice* fb, VkQueue* queue, int queueFamily, bool uploadOnly)
	: fb(fb), fbQueue(queue), mIsUploadOnly(uploadOnly)
{
	mCommandPool = CommandPoolBuilder()
		.QueueFamily(queueFamily)
		.DebugName("mCommandPool")
		.Create(fb->device.get());

	for (auto& semaphore : mSubmitSemaphore)
		semaphore.reset(new VulkanSemaphore(fb->device.get()));

	for (auto& fence : mSubmitFence)
		fence.reset(new VulkanFence(fb->device.get()));

	for (int i = 0; i < maxConcurrentSubmitCount; i++)
		mSubmitWaitFences[i] = mSubmitFence[i]->fence;

	if (!mIsUploadOnly && fb->device->GraphicsTimeQueries)
	{
		mTimestampQueryPool = QueryPoolBuilder()
			.QueryType(VK_QUERY_TYPE_TIMESTAMP, MaxTimestampQueries)
			.Create(fb->device.get());

		GetDrawCommands()->resetQueryPool(mTimestampQueryPool.get(), 0, MaxTimestampQueries);
	}
}

VkCommandBufferManager::~VkCommandBufferManager()
{
}

VulkanCommandBuffer* VkCommandBufferManager::GetTransferCommands()
{
	if (!mTransferCommands)
	{
		mTransferCommands = mCommandPool->createBuffer();
		mTransferCommands->SetDebugName("VulkanRenderDevice.mTransferCommands");
		mTransferCommands->begin();
	}
	return mTransferCommands.get();
}

VulkanCommandBuffer* VkCommandBufferManager::GetDrawCommands()
{
	if (!mDrawCommands && !mIsUploadOnly)
	{
		mDrawCommands = mCommandPool->createBuffer();
		mDrawCommands->SetDebugName("VulkanRenderDevice.mDrawCommands");
		mDrawCommands->begin();
	}
	return mDrawCommands.get();
}

std::unique_ptr<VulkanCommandBuffer> VkCommandBufferManager::CreateUnmanagedCommands()
{
	std::unique_ptr<VulkanCommandBuffer> cmds = mCommandPool->createBuffer();
	cmds->SetDebugName("VulkanRenderDevice.arbitraryCommands");
	cmds->begin();
	return cmds;
}

void VkCommandBufferManager::BeginFrame()
{
	if (mNextTimestampQuery > 0)
	{
		GetDrawCommands()->resetQueryPool(mTimestampQueryPool.get(), 0, mNextTimestampQuery);
		mNextTimestampQuery = 0;
	}
}

void VkCommandBufferManager::FlushCommands(VulkanCommandBuffer** commands, size_t count, VkQueue* queue, bool finish, bool lastsubmit)
{
	int currentIndex = mNextSubmit % maxConcurrentSubmitCount;

	if (mNextSubmit >= maxConcurrentSubmitCount)
	{
		// RS FORK -- checked. A loss here used to be ignored and reported one
		// submit later, further from whatever caused it.
		//
		// AND BOUNDED, for the same reason as WaitForCommands below: an
		// unbounded wait on a fence that never signals is a silent freeze with
		// nothing in the log. This one is the RECYCLE wait -- we are about to
		// reuse a submit slot and are waiting for its previous frame to finish
		// -- so it is reachable on any frame, not only across a teardown.
		const char* recycleWhy = nullptr;
		if (RS_WaitFencesPolled(fb->device.get(), 1, &mSubmitFence[currentIndex]->fence, kFenceWaitNs, recycleWhy))
		{
			RS_JournalCompleted(currentIndex);
		}
		else
		{
			static int recycleTimeouts = 0;
			if (recycleTimeouts == 0) RS_JournalDump("FlushCommands recycle", currentIndex, 1u, 1u);
			if (++recycleTimeouts <= 8)
			{
				Printf(TEXTCOLOR_RED "GPU FENCE TIMEOUT (submit slot %d): the previous frame in this slot -- %s.\n"
					TEXTCOLOR_NORMAL "  See Engine docs/LEVEL_CHANGE_HANG.md. Continuing so you can quit "
					"cleanly and keep the log.\n", currentIndex, recycleWhy ? recycleWhy : "unknown");
			}
		}
		vkResetFences(fb->device->device, 1, &mSubmitFence[currentIndex]->fence);
	}

	QueueSubmit submit;

	for (size_t i = 0; i < count; i++)
		submit.AddCommandBuffer(commands[i]);

	if (mNextSubmit > 0)
		submit.AddWait(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, mSubmitSemaphore[(mNextSubmit - 1) % maxConcurrentSubmitCount].get());

	auto framebuffers = fb->GetFramebufferManager();
	if (finish && framebuffers->PresentImageIndex != -1)
	{
		submit.AddWait(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, framebuffers->SwapChainImageAvailableSemaphore.get());
		submit.AddSignal(framebuffers->RenderFinishedSemaphores[framebuffers->PresentImageIndex].get());
	}

	if (!lastsubmit)
		submit.AddSignal(mSubmitSemaphore[currentIndex].get());

	// [JOURNAL] Recorded BEFORE Execute: if the submit itself throws, the attempt is still
	// on record, and an attempt with no completion is exactly what we are hunting.
	RS_JournalSubmit(currentIndex, (uint32_t)count, finish, lastsubmit, mIsUploadOnly,
		finish && framebuffers->PresentImageIndex != -1);
	submit.Execute(fb->device.get(), *queue, mSubmitFence[currentIndex].get());
	mNextSubmit++;
}

void VkCommandBufferManager::FlushCommands(bool finish, bool lastsubmit, bool uploadOnly)
{
	if (!uploadOnly)
		fb->GetRenderState()->EndRenderPass();

	if ((!uploadOnly && mDrawCommands) || mTransferCommands)
	{
		VulkanCommandBuffer* commands[2];
		size_t count = 0;

		if (mTransferCommands)
		{
			mTransferCommands->end();
			commands[count++] = mTransferCommands.get();
			TransferDeleteList->Add(std::move(mTransferCommands));
		}

		if (!uploadOnly && mDrawCommands)
		{
			mDrawCommands->end();
			commands[count++] = mDrawCommands.get();
			DrawDeleteList->Add(std::move(mDrawCommands));
		}

		FlushCommands(commands, count, fbQueue, finish, lastsubmit);

		current_rendered_commandbuffers += (int)count;
	}
}

extern int RS_RaytraceDiagFrames;

void VkCommandBufferManager::WaitForCommands(bool finish, bool uploadOnly, bool acquireImageForPresent)
{
	if (RS_RaytraceDiagFrames > 0 && !mIsUploadOnly)
	{
		Printf("  diag: WaitForCommands(finish %d, uploadOnly %d), submits so far %d\n", (int)finish, (int)uploadOnly, mNextSubmit);
		if (finish) RS_RaytraceDiagFrames--;
	}
	if (finish)
	{
		Finish.Reset();
		Finish.Clock();

		if (acquireImageForPresent)
			fb->GetFramebufferManager()->AcquireImage();

	}

	FlushCommands(finish, true, uploadOnly);

	if (finish)
	{
		if (!fb->GetVSync())
			fb->FPSLimit();

		fb->GetFramebufferManager()->QueuePresent();
	}

	int numWaitFences = min(mNextSubmit, (int)maxConcurrentSubmitCount);

	if (numWaitFences > 0)
	{
		// RS FORK -- A BOUNDED WAIT, BECAUSE AN UNBOUNDED ONE IS A SILENT HANG.
		//
		// This was UINT64_MAX: wait forever. A fence that never signals froze the
		// main thread with no error, no dump and nothing in the log -- the game
		// simply stopped, one thread spinning in the driver, and the last line
		// written was whatever happened before the frame. That is the
		// long-parked "crash on death / respawn / level change", which is none
		// of those things and is this line. Captured live off a hung process:
		//
		//   NtWaitForMultipleObjects -> WaitForMultipleObjects -> (driver)
		//   VkCommandBufferManager::WaitForCommands   here
		//   VulkanRenderDevice::Update                vk_renderdevice.cpp
		//   End2DAndUpdate / D_Display / D_DoomLoop   d_main.cpp
		//
		// THIS DOES NOT FIX THE ROOT CAUSE and is not pretending to. Something
		// loses or orphans a submit across a level teardown and its fence never
		// signals; finding which submit is the real work. What this does is turn
		// a PERMANENT SILENT HANG into a LOUD, DIAGNOSABLE FAILURE -- which is
		// the difference between a bug that survives being parked for months and
		// one somebody can act on.
		//
		// Five seconds is far beyond any legitimate frame: a GPU that has not
		// finished a frame in five seconds is not busy, it is never going to
		// finish. On timeout we say so, name the fence count, and carry on
		// rather than calling CheckVulkanError -- a hard error here would abort
		// the process on what may be a recoverable stall, and the whole point is
		// to leave the player somewhere they can quit cleanly and send a log.
		const char* why = nullptr;
		if (RS_WaitFencesPolled(fb->device.get(), (uint32_t)numWaitFences, mSubmitWaitFences, kFenceWaitNs, why))
		{
			// Every slot we were waiting on has now finished.
			for (int i = 0; i < numWaitFences; i++) RS_JournalCompleted(i);
		}
		else
		{
			static int timeouts = 0;
			if (timeouts == 0) RS_JournalDump("WaitForCommands", -1, RS_LastStillWaiting, (uint32_t)numWaitFences);
			if (++timeouts <= 8)
			{
				Printf(TEXTCOLOR_RED "GPU FENCE TIMEOUT: %d submit fence(s) -- %s.\n"
					TEXTCOLOR_NORMAL "  The renderer is waiting on work the GPU never finished. This is the "
					"level-change / respawn hang;\n  see Engine docs/LEVEL_CHANGE_HANG.md. Continuing so you "
					"can quit cleanly and keep the log.\n", numWaitFences, why ? why : "unknown");
			}
		}
		vkResetFences(fb->device->device, numWaitFences, mSubmitWaitFences);
	}

	DeleteFrameObjects(uploadOnly);

	// REMAROTH 2026-12-04 -- THE DEVICE LOSS AFTER A LEVEL CHANGE ("invalid READ", effect lights taking ray-traced
	// shadow rows). A wait in the middle of a frame has just destroyed everything on the draw delete list. On the first
	// frame of a new level that list holds the old level's acceleration structure (VkRaytrace::Reset, from SetLevelMesh),
	// while the fixed descriptor set written at BeginFrame still names it; the frame's remaining draws then traced rays
	// into freed memory. Seen on the owner's PC: MAUSO1EA <-> MAS4 by script lost the device at the 9th map start, every
	// run, at the same address; r_effectlights_walls 0 (no ray queries) ran 25 with none. The set is written again from
	// what exists now, so every bind after this point (VkRenderState fetches it at each bind) names live objects.
	if (!finish && !uploadOnly && fb->GetDescriptorSetManager() != nullptr)
		fb->GetDescriptorSetManager()->RefreshFixedSetAfterWait();
	mNextSubmit = 0;

	if (finish)
	{
		Finish.Unclock();
		rendered_commandbuffers = current_rendered_commandbuffers;
		current_rendered_commandbuffers = 0;
	}
}

void VkCommandBufferManager::DeleteFrameObjects(bool uploadOnly)
{
	TransferDeleteList = std::make_unique<DeleteList>();
	if (!uploadOnly)
		DrawDeleteList = std::make_unique<DeleteList>();
}

void VkCommandBufferManager::PushGroup(const FString& name, int timestampViews)
{
	// RS FORK -- the checkpoint is recorded whether or not "stat gpu" is on: a
	// device loss does not wait for anybody to be profiling.
	const char* started = InternCheckpointLabel("started ", name);
	LastGroup = started;
	mCheckpointStack.push_back(InternCheckpointLabel("finished ", name));
	GpuCheckpoint(started);

	if (!gpuStatActive)
		return;

	// RS FORK -- reserve timestampViews indices (see the header); with the
	// default of one this is the old "< MaxTimestampQueries" test and "++".
	if (mNextTimestampQuery + timestampViews <= MaxTimestampQueries && fb->device->GraphicsTimeQueries)
	{
		TimestampQuery q;
		q.name = name;
		q.startIndex = mNextTimestampQuery;
		mNextTimestampQuery += timestampViews;
		q.endIndex = 0;
		GetDrawCommands()->writeTimestamp(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, mTimestampQueryPool.get(), q.startIndex);
		mGroupStack.push_back(timeElapsedQueries.size());
		timeElapsedQueries.push_back(q);
	}
}

void VkCommandBufferManager::PopGroup(int timestampViews)
{
	// RS FORK -- see PushGroup.
	if (!mCheckpointStack.empty())
	{
		GpuCheckpoint(mCheckpointStack.back());
		mCheckpointStack.pop_back();
	}

	if (!gpuStatActive || mGroupStack.empty())
		return;

	TimestampQuery& q = timeElapsedQueries[mGroupStack.back()];
	mGroupStack.pop_back();

	// RS FORK -- as in PushGroup.
	if (mNextTimestampQuery + timestampViews <= MaxTimestampQueries && fb->device->GraphicsTimeQueries)
	{
		q.endIndex = mNextTimestampQuery;
		mNextTimestampQuery += timestampViews;
		GetDrawCommands()->writeTimestamp(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, mTimestampQueryPool.get(), q.endIndex);
	}
}

void VkCommandBufferManager::UpdateGpuStats()
{
	uint64_t timestamps[MaxTimestampQueries];
	if (mNextTimestampQuery > 0)
		mTimestampQueryPool->getResults(0, mNextTimestampQuery, sizeof(uint64_t) * mNextTimestampQuery, timestamps, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);

	double timestampPeriod = fb->device->PhysicalDevice.Properties.Properties.limits.timestampPeriod;

	gpuStatOutput = "";
	for (auto& q : timeElapsedQueries)
	{
		if (q.endIndex <= q.startIndex)
			continue;

		int64_t timeElapsed = max(static_cast<int64_t>(timestamps[q.endIndex] - timestamps[q.startIndex]), (int64_t)0);
		double timeNS = timeElapsed * timestampPeriod;

		FString out;
		out.Format("%s=%04.2f ms\n", q.name.GetChars(), timeNS / 1000000.0f);
		gpuStatOutput += out;

		// RS FORK -- r_perflog accumulates the same numbers over its window.
		// Checked per group, so with no groups timed this costs nothing.
		if (*r_perflog > 0)
			PerfLog::AddGpuSample(q.name.GetChars(), timeNS / 1000000.0);
	}
	timeElapsedQueries.clear();
	mGroupStack.clear();

	gpuStatActive = keepGpuStatActive;
	keepGpuStatActive = false;
}
