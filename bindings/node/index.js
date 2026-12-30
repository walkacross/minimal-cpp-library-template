'use strict'

// Loads build/Release/libminimal.node if it was compiled locally, otherwise the
// matching file from prebuilds/.
const native = require('pkg-prebuilds')(__dirname, require('./binding-options'))

const { config, data_container } = native.intermediate

// The abstract C++ base classes have nothing to construct, so they exist only
// here. Linking them into the prototype chain makes `instanceof` work.
function abstract_class(name, Base = Object) {
  const cls = {
    [name]: class {
      constructor() {
        throw new TypeError(`${name} is abstract and cannot be instantiated`)
      }
    },
  }[name]
  return derive(cls, Base)
}

function derive(cls, Base) {
  Object.setPrototypeOf(cls.prototype, Base.prototype)
  return cls
}

config.PretrainedConfig = abstract_class('PretrainedConfig')
derive(config.ProjectConfig, config.PretrainedConfig)

data_container.Select = abstract_class('Select')
data_container.Select_Column = abstract_class('Select_Column', data_container.Select)
derive(data_container.Select_Contains, data_container.Select_Column)
derive(data_container.Select_Not, data_container.Select)
derive(data_container.Select_And, data_container.Select)
derive(data_container.Select_Or, data_container.Select)

// Written out one by one: Node finds the names for `import { finance } from
// 'libminimal'` by scanning this file, it does not run it.
exports.basics = native.basics
exports.external = native.external
exports.finance = native.finance
exports.global_ = native.global_
exports.intermediate = native.intermediate
exports.utility = native.utility
