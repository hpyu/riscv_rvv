#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

struct SimpleBbox3D {
  float box3d_r;
  float box3d_l;
  float box3d_w;
  float box3d_h;
  float box3d_corners3d[3][8];
};

void Get3DBboxCornersNormalV1(float *ct, SimpleBbox3D &box3d) {
  auto &[box3d_r, box3d_l, box3d_w, box3d_h, box3d_corners3d] = box3d;
  float c = std::cos(box3d_r);
  float s = std::sin(box3d_r);
  float l = box3d_l * 0.5f;
  float w = box3d_w * 0.5f;
  float h = box3d_h;
  float rot[3][3] = {{c, 0.0f, s}, {0.0f, 1.0f, 0.0f}, {-s, 0.0f, c}};
  float corners[3][8] = {{l, l, -l, -l, l, l, -l, -l},
                         {0.0f, 0.0f, 0.0f, 0.0f, -h, -h, -h, -h},
                         {w, -w, -w, w, w, -w, -w, w}};
  for (int row = 0; row < 8; ++row) {
    for (int col = 0; col < 3; ++col) {
      box3d_corners3d[col][row] = rot[col][0] * corners[0][row] +
                                  rot[col][1] * corners[1][row] +
                                  rot[col][2] * corners[2][row] + ct[col];
    }
  }
}

static std::vector<SimpleBbox3D> BuildRandomBoxes(std::size_t n) {
  std::vector<SimpleBbox3D> boxes(n);
  std::mt19937 rng(42u);
  std::uniform_real_distribution<float> rot_dist(-3.1415926f, 3.1415926f);
  std::uniform_real_distribution<float> len_dist(1.0f, 10.0f);
  std::uniform_real_distribution<float> wid_dist(1.0f, 5.0f);
  std::uniform_real_distribution<float> hei_dist(1.0f, 4.0f);

  for (auto &b : boxes) {
    b.box3d_r = rot_dist(rng);
    b.box3d_l = len_dist(rng);
    b.box3d_w = wid_dist(rng);
    b.box3d_h = hei_dist(rng);
  }
  return boxes;
}

static float BenchOnceUs(std::size_t n) {
  auto boxes = BuildRandomBoxes(n);
  float ct[3] = {1.5f, -2.0f, 0.75f};
  volatile float sink = 0.0f;

  // Warm up to reduce first-run noise.
  for (auto &b : boxes) {
    Get3DBboxCornersNormalV1(ct, b);
    sink += b.box3d_corners3d[0][0];
  }

  // Rebuild input outside timing so generation cost is excluded.
  boxes = BuildRandomBoxes(n);
  auto t0 = std::chrono::steady_clock::now();
  for (auto &b : boxes) {
    Get3DBboxCornersNormalV1(ct, b);
  }
  auto t1 = std::chrono::steady_clock::now();
  for (const auto &b : boxes) {
    sink += b.box3d_corners3d[0][0];
  }
  (void)sink;

  std::chrono::duration<float, std::micro> elapsed = t1 - t0;
  return elapsed.count();
}

int main() {
  const std::array<std::size_t, 4> cases = {10, 1000, 10000, 100000};

  std::cout << std::fixed << std::setprecision(3);
  std::cout << "Benchmark Get3DBboxCornersNormalV1 (unit: us)\n";
  std::cout << std::setw(12) << "boxes"
            << std::setw(16) << "total_us"
            << std::setw(20) << "avg_us_per_box" << "\n";
  std::cout << std::string(48, '-') << "\n";

  for (std::size_t n : cases) {
    float total_us = BenchOnceUs(n);
    float avg_us = total_us / static_cast<float>(n);
    std::cout << std::setw(12) << n << std::setw(16) << total_us
              << std::setw(20) << avg_us << "\n";
  }

  return 0;
}