// MeshLoader::load (assimp importers -> BVHModel build). The first byte picks the BV type and
// the file suffix assimp uses to pick its importer; the rest is the mesh file.
#include "fuzz_common.h"
#include "coal/mesh_loader/loader.h"
#include "coal/BVH/BVH_model.h"
using namespace coal;
static const char* kSuffix[] = {".obj", ".stl", ".ply", ".off", ".dae", ".3ds"};
static const NODE_TYPE kBV[] = {BV_AABB, BV_OBB, BV_RSS, BV_kIOS, BV_OBBRSS,
                                BV_KDOP16, BV_KDOP18, BV_KDOP24};
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  uint8_t sel = data[0];
  std::string path = fz::scratch_file(data + 1, size - 1, kSuffix[(sel >> 3) % 6]);
  if (path.empty()) return 0;
  try {
    MeshLoader loader(kBV[sel & 7]);
    BVHModelPtr_t m = loader.load(path, Vec3s::Ones());
    if (m) {
      Box box(1, 1, 1);
      CollisionRequest req(CONTACT, 4);
      fz::query(m.get(), Transform3s(), &box, Transform3s(), req, false);
    }
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
