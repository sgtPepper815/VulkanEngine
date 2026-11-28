#include <fstream>
#include <vector>
#include <stdexcept>

std::vector<uint32_t> load_shader(const char* path)
{
    std::ifstream file(path, std::ios::ate | std::ios::binary);

    if (!file.is_open())
        throw std::runtime_error("Failed to open shader");

    size_t size = static_cast<size_t>(file.tellg());

    if (size == 0 || size % 4 != 0)
        throw std::runtime_error("Invalid shader size");

    std::vector<uint32_t> code(size / 4);

    file.seekg(0);

    if (!file.read(reinterpret_cast<char*>(code.data()), size))
        throw std::runtime_error("Failed to read shader");

    return code;
}