#ifndef GRAPHIHCS_FLOWER_HPP
#define GRAPHIHCS_FLOWER_HPP

#include "garden_utils.hpp"
#include <string>
#include <string_view>
#include <random>

/*
 * Flower will hold information on itself and how to draw itself by referencing a file.
 *
 * The flower class will hold information on the L-System used to generate it.
 *
 * Interface:
 * 1. generate(std::string characters, int seed);
 * 2. clear();
 * 3. getData(); let someone else get the data and use that to draw
 * 4. saveData(std::string file_path);
 */

namespace garden_3d {

class Flower {
private:
  FlowerData _data;
  int _seed;
  std::mt19937 _gen;
  const int STEM_BITS = 12; // PETAL_BITS = 32 - STEM_BITS = 20 right now

public:

  Flower(int seed, const std::string& default_flower);
  bool generate(unsigned int randomId);
  bool generate(std::string_view text);
  bool loadData(const std::string& filename);
  FlowerData getData() const;
  void clear();
  bool saveData(const std::string& file_path);
  void changeSeed(int seed);

private:
};

};

#endif
