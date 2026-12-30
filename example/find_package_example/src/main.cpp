#include <iostream>
#include <nlohmann/json.hpp>
#include <libminimal/libminimal.h>

int main()
{
    // 验证 nlohmann_json 可用（由 libminimal PUBLIC 传递，无需消费者手动 find_package）
    nlohmann::json j = {{"name", "libminimal"}, {"version", "0.1.0"}};
    std::cout << j.dump(2) << std::endl;

    // 验证 libminimal 本身已链接
    std::cout << "3 + 5 = " << libminimal::basics::add(3, 5) << std::endl;

    return 0;
}
