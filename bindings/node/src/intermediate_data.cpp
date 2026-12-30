#include "bindings.h"

#include <libminimal/intermediate/data_io/data_reader.h>

namespace libminimal_node {

void bind_intermediate_data(Napi::Object intermediate) {
    Napi::Object m = define_namespace(intermediate, "data");
    define<&libminimal::intermediate::data::read_trading_data>(m, "read_trading_data");
}

}  // namespace libminimal_node
