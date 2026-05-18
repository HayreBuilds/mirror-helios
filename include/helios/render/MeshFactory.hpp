#pragma once
#include "helios/render/Mesh.hpp"

namespace helios::MeshFactory {

// A smooth UV sphere centred at the origin. Normals are the unit position
// (correct for a sphere); UVs map longitude->u, latitude->v. Defaults are tuned
// to look round at default zoom (docs/05, FR-09, G4).
Mesh makeUVSphere(float radius = 1.0f, int sectors = 64, int stacks = 48);

// A faint orbit ring on the ecliptic (XZ plane, y=0): a LINE_LOOP of `segments`
// points at `radius`. Drawn in the transparent pass. FR-04.
Mesh makeOrbitRing(float radius, int segments = 256);

// A unit cube [-1,1]^3, positions only (normals/uvs zero), wound as 12 triangles.
// Sampled from the inside by the skybox program, so it is drawn with culling off.
// FR-05.
Mesh makeSkyboxCube();

// A flat annulus on the XZ plane (y=0) from `inner` to `outer` radius, `segments`
// around. Normal is +Y; uv.x is the radial fraction (inner=0 → outer=1), uv.y the
// angular fraction. Used for Saturn's ring, drawn double-sided + transparent.
// FR-07.
Mesh makeRingAnnulus(float inner, float outer, int segments = 192);

} // namespace helios::MeshFactory
