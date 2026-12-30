#pragma once

#include "bind.h"

namespace libminimal_node {

// One function per C++ namespace, each defined in the file of the same name.
void bind_basics(Napi::Object root);
void bind_finance(Napi::Object root);
void bind_utility(Napi::Object root);
void bind_intermediate_config(Napi::Object intermediate);
void bind_intermediate_data(Napi::Object intermediate);
void bind_intermediate_data_container(Napi::Object intermediate);

}  // namespace libminimal_node
