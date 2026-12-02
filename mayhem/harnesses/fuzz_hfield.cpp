// HeightField<AABB|OBBRSS> construction, updateHeights and hfield-shape collide/distance.
#include "fuzz_common.h"
#include "coal/hfield.h"
using namespace coal;
template <typename BV>
static void run(FuzzedDataProvider& p) {
  int rows = p.ConsumeIntegralInRange<int>(2, 24), cols = p.ConsumeIntegralInRange<int>(2, 24);
  MatrixXs h(rows, cols);
  for (int i = 0; i < rows; ++i) for (int j = 0; j < cols; ++j) h(i, j) = fz::scalar(p, -5, 5);
  Scalar xd = fz::scalar(p, 1e-2, 10), yd = fz::scalar(p, 1e-2, 10);
  Scalar minh = fz::scalar(p, -10, 0);
  HeightField<BV> hf(xd, yd, h, minh);
  std::unique_ptr<ShapeBase> s(fz::shape(p));
  Transform3s ta = fz::transform(p), tb = fz::transform(p, true);
  CollisionRequest req = fz::request(p);
  fz::query(&hf, ta, s.get(), tb, req, false);
  if (p.ConsumeBool()) {
    MatrixXs h2(rows, cols);
    for (int i = 0; i < rows; ++i) for (int j = 0; j < cols; ++j) h2(i, j) = fz::scalar(p, -5, 5);
    hf.updateHeights(h2);
    CollisionResult r; collide(&hf, ta, s.get(), tb, req, r);
  }
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzedDataProvider p(data, size);
  try {
    if (p.ConsumeBool()) run<AABB>(p); else run<OBBRSS>(p);
  } catch (const std::exception&) {
  }
  return 0;
}
