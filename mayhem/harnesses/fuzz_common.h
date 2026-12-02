// Shared helpers for the coal fuzz harnesses (mayhem/ layer, not upstream code).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <fuzzer/FuzzedDataProvider.h>

#include "coal/collision.h"
#include "coal/distance.h"
#include "coal/contact_patch.h"
#include "coal/shape/geometric_shapes.h"
#include "coal/math/transform.h"

namespace fz {
using namespace coal;

// Bounded finite scalar in [lo, hi].
inline Scalar scalar(FuzzedDataProvider& p, Scalar lo, Scalar hi) {
  return p.ConsumeFloatingPointInRange<Scalar>(lo, hi);
}
inline Vec3s vec(FuzzedDataProvider& p, Scalar lo, Scalar hi) {
  Scalar x = scalar(p, lo, hi), y = scalar(p, lo, hi), z = scalar(p, lo, hi);
  return Vec3s(x, y, z);
}
// `flip` maps the translation from the other end of its range, so the two poses of a pair built
// from an empty/all-zero stream are apart (libFuzzer always runs the empty input first).
inline Transform3s transform(FuzzedDataProvider& p, bool flip = false) {
  Scalar w = scalar(p, -1, 1), x = scalar(p, -1, 1), y = scalar(p, -1, 1), z = scalar(p, -1, 1);
  Quats q(w, x, y, z);
  if (q.norm() < 1e-3) q = Quats::Identity();
  q.normalize();
  Vec3s t = vec(p, -5, 5);
  return Transform3s(q, flip ? Vec3s(-t) : t);
}
// A primitive shape with bounded, strictly positive parameters (coal's constructors
// require positive sizes).
inline ShapeBase* shape(FuzzedDataProvider& p) {
  // Full range (1e-3, 5]; mapped from the top so an all-zero/empty stream gives unit-size shapes
  // (libFuzzer always runs the empty input first) rather than the degenerate extreme.
  auto pos = [&p]() { return Scalar(5) - scalar(p, 0, 5 - 1e-3); };
  switch (p.ConsumeIntegralInRange<int>(0, 8)) {
    case 0: { Scalar a = pos(), b = pos(), c = pos(); return new Box(a, b, c); }
    case 1: return new Sphere(pos());
    case 2: { Scalar a = pos(), b = pos(), c = pos(); return new Ellipsoid(a, b, c); }
    case 3: { Scalar r = pos(), l = pos(); return new Capsule(r, l); }
    case 4: { Scalar r = pos(), l = pos(); return new Cone(r, l); }
    case 5: { Scalar r = pos(), l = pos(); return new Cylinder(r, l); }
    case 6: { Vec3s n = vec(p, -1, 1); if (n.norm() < 1e-3) n = Vec3s::UnitZ();
              return new Halfspace(n.normalized(), scalar(p, -5, 5)); }
    case 7: { Vec3s n = vec(p, -1, 1); if (n.norm() < 1e-3) n = Vec3s::UnitZ();
              return new Plane(n.normalized(), scalar(p, -5, 5)); }
    default: { Vec3s a = vec(p, -5, 5), b = vec(p, -5, 5), c = vec(p, -5, 5);
               return new TriangleP(a, b, c); }
  }
}
inline CollisionRequest request(FuzzedDataProvider& p) {
  CollisionRequest req;
  req.enable_contact = p.ConsumeBool();
  req.num_max_contacts = p.ConsumeIntegralInRange<size_t>(1, 8);
  req.security_margin = scalar(p, 0, 0.5);
  req.break_distance = scalar(p, 0, 1);
  return req;
}
// Runs collide + distance (+ contact patch) between two geometries; the query results are
// consumed so the compiler cannot drop them.
inline void query(const CollisionGeometry* a, const Transform3s& ta,
                  const CollisionGeometry* b, const Transform3s& tb,
                  const CollisionRequest& creq, bool patch) {
  CollisionResult cres;
  collide(a, ta, b, tb, creq, cres);
  if (patch && cres.isCollision()) {
    ContactPatchRequest preq(cres.numContacts());
    ContactPatchResult pres(preq);
    computeContactPatch(a, ta, b, tb, cres, preq, pres);
  }
  DistanceRequest dreq(true);
  DistanceResult dres;
  distance(a, ta, b, tb, dreq, dres);
  volatile Scalar sink = dres.min_distance; (void)sink;
}
// Writes data to a private scratch file under $TMPDIR with the given suffix; returns its path.
inline std::string scratch_file(const uint8_t* data, size_t size, const char* suffix) {
  const char* tmp = getenv("TMPDIR");
  std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/coalfuzzXXXXXX" + suffix;
  int fd = mkstemps(&path[0], (int)strlen(suffix));
  if (fd < 0) return std::string();
  size_t off = 0;
  while (off < size) { ssize_t n = write(fd, data + off, size - off); if (n <= 0) break; off += n; }
  close(fd);
  return path;
}
}  // namespace fz
