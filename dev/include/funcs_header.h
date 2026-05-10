#include <vector>

extern sdr_global *all_bits;

std::vector<int> generate_bits(std::vector<int> &bits, int size);
std::vector<int> modulator(std::vector<int> &bits);
std::vector<int> upsampling(std::vector<int> &bits, std::vector<int> &new_bits);
std::vector<int> convolution(std::vector<int> &bits, std::vector<int> &new_bits);