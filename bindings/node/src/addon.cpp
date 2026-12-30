#include "bindings.h"

// The addon keeps no global JavaScript state, so Node can load it into several
// threads (worker_threads) at the same time.
static Napi::Object init(Napi::Env, Napi::Object exports) {
    using namespace libminimal_node;

    bind_basics(exports);
    bind_finance(exports);
    bind_utility(exports);

    Napi::Object intermediate = define_namespace(exports, "intermediate");
    bind_intermediate_config(intermediate);
    bind_intermediate_data(intermediate);
    bind_intermediate_data_container(intermediate);
    return exports;
}

NODE_API_MODULE(libminimal, init)
