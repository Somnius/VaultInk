#pragma once
#include <string>
#include <vector>
namespace vaultfiles {
struct Vault {
  std::string name;
  std::string path;
};
inline std::vector<Vault> findVaults() { return {{"V", "/Vaults/V"}}; }
inline std::string indexPathFor(const std::string&) { return "/.vaultink/1/index.tsv"; }
inline const Vault* vaultOf(const std::vector<Vault>& vaults, const std::string& path) {
  return path.rfind(vaults[0].path + "/", 0) == 0 ? &vaults[0] : nullptr;
}
}  // namespace vaultfiles
