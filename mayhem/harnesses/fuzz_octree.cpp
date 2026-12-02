// MeshLoader::loadOctree (.bt binary octomap) -> OcTree, toBoxes, and octree-shape traversals.
#include "fuzz_common.h"
#include "coal/mesh_loader/loader.h"
#include "coal/octree.h"
using namespace coal;
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string path = fz::scratch_file(data, size, ".bt");
  if (path.empty()) return 0;
  try {
    MeshLoader loader;
    CollisionGeometryPtr_t g = loader.loadOctree(path);
    auto* t = dynamic_cast<OcTree*>(g.get());
    // loadOctree ignores octomap's readBinary() failure and returns an empty tree; a consumer
    // only queries a tree that actually loaded nodes.
    if (t && t->getTree() && t->getTree()->size() > 0) {
      std::vector<Vec6s> boxes = t->toBoxes();
      volatile size_t sink = boxes.size(); (void)sink;
      t->computeLocalAABB();
      Box box(1, 1, 1); Sphere s(0.5);
      CollisionRequest req(CONTACT, 4);
      fz::query(t, Transform3s(), &box, Transform3s(), req, false);
      fz::query(t, Transform3s(), &s, Transform3s(Vec3s(0.2, 0.1, 0)), req, false);
    }
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
