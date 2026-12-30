#include "bindings.h"

#include <libminimal/utility.h>

namespace libminimal_node {

void bind_utility(Napi::Object root) {
    Napi::Object m = define_namespace(root, "utility");
    define<&libminimal::utility::vector2vector>(m, "vector2vector");
}

}  // namespace libminimal_node
