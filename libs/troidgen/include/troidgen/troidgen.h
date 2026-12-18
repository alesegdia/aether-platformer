#pragma once

// troidgen: procedural room-layout generator for metroidvania worlds.
// C++ port of the original library used by Demux (com.alesegdia.troidgen), same algorithm and quirks,
// driven by a seedable Random (troidgen/Random.h) so one seed always gives the same world.

#include "troidgen/FloatMath.h"
#include "troidgen/GenerationError.h"
#include "troidgen/Geometry.h"
#include "troidgen/GraphBuilder.h"
#include "troidgen/GroupExtractor.h"
#include "troidgen/Interfaces.h"
#include "troidgen/LayoutBuilder.h"
#include "troidgen/LinkBuilder.h"
#include "troidgen/Matrix2D.h"
#include "troidgen/OverlapSolver.h"
#include "troidgen/Random.h"
#include "troidgen/RestrictionSet.h"
#include "troidgen/Room.h"
#include "troidgen/RoomProviders.h"
#include "troidgen/Util.h"
#include "troidgen/Validators.h"
