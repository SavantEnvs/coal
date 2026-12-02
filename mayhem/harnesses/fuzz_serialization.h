// Polymorphic Boost.Serialization load of shared_ptr<CollisionGeometry> plus a follow-up query.
#pragma once
#include "fuzz_common.h"
#include "coal/BVH/BVH_model.h"
#include "coal/hfield.h"
#include "coal/octree.h"
#include "coal/serialization/archive.h"
#include "coal/serialization/memory.h"
#include "coal/serialization/geometric_shapes.h"
#include "coal/serialization/convex.h"
#include "coal/serialization/BVH_model.h"
#include "coal/serialization/hfield.h"
#include "coal/serialization/octree.h"
#include "coal/serialization/collision_data.h"
#include "coal/serialization/contact_patch.h"
#include "coal/serialization/transform.h"
#include <boost/archive/archive_exception.hpp>

namespace fz {
// After a successful load, exercise the decoded geometry the way a consumer would.
inline void use_geometry(const std::shared_ptr<coal::CollisionGeometry>& g) {
  if (!g) return;
  g->computeLocalAABB();
  coal::Sphere s(1);
  coal::CollisionRequest req(coal::CONTACT, 4);
  query(g.get(), coal::Transform3s(), &s, coal::Transform3s(), req, false);
}
}  // namespace fz
