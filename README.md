build:
  clang++ -I"abseil-cpp" -mprefer-vector-width=512 -march=native -O3 -std=c++23 -o 26_7_alg 26_7_alg.cpp

test:
  ./26_7_alg

results:
  cat vectors.txt
