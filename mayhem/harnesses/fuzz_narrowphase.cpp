// collide / distance / computeContactPatch on a pair of primitive shapes (GJK/EPA, the
// specialised shape-shape solvers, the contact-patch solver).
#include "fuzz_common.h"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzedDataProvider p(data, size);
  std::unique_ptr<coal::ShapeBase> a(fz::shape(p)), b(fz::shape(p));
  coal::Transform3s ta = fz::transform(p), tb = fz::transform(p, true);
  coal::CollisionRequest req = fz::request(p);
  try {
    fz::query(a.get(), ta, b.get(), tb, req, true);
  } catch (const std::exception&) {
  }
  return 0;
}
