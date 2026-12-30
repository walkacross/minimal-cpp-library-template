'use strict'

// Describes the prebuilt binaries to pkg-prebuilds. napi_versions must match
// NAPI_VERSION in CMakeLists.txt and "binary" in package.json.
module.exports = {
  name: 'libminimal',
  napi_versions: [8],
}
