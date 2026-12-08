// Empty generated function tables used to link the runtime without a disc.
#include <cstddef>


#include "arm_guest.hpp"
#include "guest.hpp"

namespace qilin::rt {
extern const FnEntry g_functions[] = {{0, nullptr, false, false}};
extern const size_t g_function_count = 0;
extern const char g_lifted_sha256[] = "";
extern const JumpSiteEntry g_jump_sites[] = {{0, nullptr}};
extern const size_t g_jump_site_count = 0;
}  // namespace qilin::rt

namespace qilin::arm_rt {
extern const FnEntry g_functions[] = {{0, nullptr}};
extern const unsigned g_function_count = 0;
extern const char g_driver_sha256[] = "";
}  // namespace qilin::arm_rt

namespace qilin::armgen {
void arm_000000(arm_rt::Context&) {}
void arm_00001c(arm_rt::Context&) {}
}  // namespace qilin::armgen
