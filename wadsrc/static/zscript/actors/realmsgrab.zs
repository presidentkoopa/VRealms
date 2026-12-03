//
// An item's picture lying in a Realms level. RSQ Distance Grab used to take these; since 2026-12-03 (owner: one grab
// system) the hands' own pickup does (src/roth/roth_vrpick.cpp UpdatePickup / PickupGrip, the original's use on it),
// and the class is a LoaderProp in all but name.
//

// A PICTURE OBJECT THAT IS AN ITEM (roth_objects.cpp Pending::plainPicture), spawned in place of LoaderProp, with
// LoaderProp's flags (loaderprop.zs says why each), NOINTERACTION included.
//
// RESTING WHERE THE MAP PUT IT. LoaderProp's NOINTERACTION is what keeps P_ZMovement from snapping a prop the
// map placed below its floor back up to the floor (loaderprop.zs, measured). Without it, the actor does not
// tick at all until something moves it -- the grab's flight, its carry, its throw -- so it lies exactly where
// the original drew it; from the first move on it is an ordinary thing in the world.
class RealmsTakeable : Inventory
{
	bool realmsMoved;      // something moved it from where the map put it
	private bool realmsRestKnown;
	private Vector3 realmsRest;

	Default
	{
		+NOGRAVITY;
		+NOINTERACTION;
		+NOTELEPORT;
		+DONTSPLASH;
		+NOTONAUTOMAP;
		+SYNCHRONIZED;
		+NODAMAGE;
		-SPECIAL;          // never taken by walking into it: the original takes an item by its click alone
		-COUNTITEM;
	}

	override void Tick()
	{
		if (!bNOINTERACTION && !realmsMoved)
		{
			if (!realmsRestKnown) { realmsRest = Pos; realmsRestKnown = true; }
			if (Pos == realmsRest && Vel == (0, 0, 0)) return;
			realmsMoved = true;
		}
		Super.Tick();
	}

	// Never the engine's pickup: the original's, through the catch (RealmsGrabEventService).
	override bool TryPickup(in out Actor toucher) { return false; }

	States
	{
	Spawn:
		TNT1 A -1;
		Stop;
	}
}
