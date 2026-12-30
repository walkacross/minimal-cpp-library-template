import assert from 'node:assert/strict'
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { createRequire } from 'node:module'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { after, describe, test } from 'node:test'
import { fileURLToPath } from 'node:url'
import { Worker } from 'node:worker_threads'

import * as libminimal from 'libminimal'
import { basics, external, finance, global_, intermediate, utility } from 'libminimal'

const { config, data, data_container } = intermediate

const ROOT = fileURLToPath(new URL('../../../', import.meta.url))
const read_json = (path: string) => JSON.parse(readFileSync(join(ROOT, path), 'utf8'))
const API = read_json('bindings/contract/api.json')
const GOLDEN = read_json('bindings/contract/golden.json')

const temporary = mkdtempSync(join(tmpdir(), 'libminimal-'))
after(() => rmSync(temporary, { recursive: true }))

function assert_close(actual: number, expected: number, message?: string) {
  const tolerance = 1e-12 + 1e-9 * Math.abs(expected)
  assert.ok(Math.abs(actual - expected) <= tolerance, `${message ?? 'value'}: ${actual} != ${expected}`)
}

function make_stock() {
  return new finance.Stock(
    ['2020-01-01', '2020-01-02'], ['10', '20'], ['12', '24'], ['9', '18'], ['11', '22'], ['100', '200'], ['A', 'A'],
  )
}

function make_sheet() {
  const sheet = new data_container.Spreadsheet()
  sheet.set_column_names(['name'])
  for (const name of ['flippity', 'dippity', 'hoppity']) sheet.add_row([name])
  return sheet
}

describe('contract shared with C++ and Python', () => {
  const resolve = (path: string) =>
    path.split('.').filter(Boolean).reduce((target: any, name) => target[name], createRequire(import.meta.url)('libminimal'))

  for (const [path, names] of Object.entries<string[]>(API.modules)) {
    test(`names in libminimal.${path}`, () => assert.deepEqual(Object.keys(resolve(path)).sort(), [...names].sort()))
  }

  for (const [path, names] of Object.entries<string[]>(API.classes)) {
    test(`members of ${path}`, () => {
      const members = new Set<string>()
      for (let p = resolve(path).prototype; p !== Object.prototype; p = Object.getPrototypeOf(p)) {
        for (const name of Object.getOwnPropertyNames(p)) members.add(name)
      }
      members.delete('constructor')
      assert.deepEqual([...members].sort(), [...names].sort())
    })
  }

  test('names are available as ESM imports', () => {
    for (const name of API.modules['']) assert.ok(name in libminimal, name)
  })

  const functions: Record<string, (...args: any[]) => unknown> = {
    add: basics.add,
    check_anormaly: basics.check_anormaly,
    try_ouptut_is_tuple: basics.try_ouptut_is_tuple,
    vector2vector: utility.vector2vector,
  }
  for (const [name, fn] of Object.entries(functions)) {
    test(`golden ${name}`, () => {
      for (const { args, expected } of GOLDEN[name]) assert.deepEqual(fn(...args), expected)
    })
  }

  for (const { name, args, all_performance } of GOLDEN.risk) {
    test(`golden Risk: ${name}`, () => {
      const [returns, benchmark, risk_free_rate, frequency] = args
      const actual: Record<string, number> = { ...new finance.Risk(returns, benchmark, risk_free_rate, frequency).all_performance() }
      assert.deepEqual(Object.keys(actual).sort(), Object.keys(all_performance).sort())
      for (const key in all_performance) assert_close(actual[key], all_performance[key], key)
    })
  }

  test('golden read_trading_data', () => {
    const { path, row_count, first_key, first_row } = GOLDEN.read_trading_data
    const rows = data.read_trading_data(join(ROOT, path))
    assert.equal(Object.keys(rows).length, row_count)
    assert.equal(Object.keys(rows)[0], first_key)
    assert.deepEqual(rows[first_key], first_row)
  })

  test('package.json has the version from CMakeLists.txt', () => {
    const cmake = readFileSync(join(ROOT, 'CMakeLists.txt'), 'utf8')
    assert.equal(read_json('package.json').version, /project\(libminimal VERSION ([0-9.]+)/.exec(cmake)?.[1])
  })
})

describe('type conversion', () => {
  test('wrong argument types throw a TypeError', () => {
    // Each @ts-expect-error also checks index.d.ts: tsc fails if the line compiles.
    assert.throws(() => basics.add(1.5, 2), TypeError)
    assert.throws(() => basics.add(2 ** 31, 0), TypeError)
    assert.throws(() => basics.add(NaN, 0), TypeError)
    // @ts-expect-error
    assert.throws(() => basics.add('1', 2), TypeError)
    // @ts-expect-error
    assert.throws(() => basics.add(1), TypeError)
    // @ts-expect-error
    assert.throws(() => utility.vector2vector(['x'], 2), TypeError)
    // @ts-expect-error
    assert.throws(() => new data_container.Select_Not(null), TypeError)
    // @ts-expect-error
    assert.throws(() => new data_container.Select_Not(make_sheet()), TypeError)
    // @ts-expect-error
    assert.throws(() => new data_container.Select_Not({ select: () => true }), TypeError)
    // @ts-expect-error
    assert.throws(() => new data_container.Select_Contains(null, 'a', 'b'), TypeError)
    // @ts-expect-error
    assert.throws(() => make_sheet().set_selection(undefined), TypeError)
  })

  test('a method cannot be applied to a foreign object', () => {
    const { get } = Object.getOwnPropertyDescriptor(config.ProjectConfig.prototype, 'input_dim')!
    assert.throws(() => get!.call(make_stock()), TypeError)
    assert.throws(() => get!.call({}))
    assert.throws(() => finance.Stock.prototype.getOpen.call(make_sheet() as any, 0), TypeError)
    const forged = Object.create(data_container.Select_Contains.prototype)
    assert.throws(() => make_sheet().set_selection(forged), TypeError)
  })

  test('Float64Array, including a view into a larger buffer', () => {
    assert.deepEqual(utility.vector2vector(new Float64Array([1, 2]), 3), [3, 6])
    assert.deepEqual(utility.vector2vector(new Float64Array([1, 2, 3, 4]).subarray(1, 3), 2), [4, 6])
  })

  test('default arguments', () => {
    assert_close(new finance.Risk([0.1, 0.1], []).return_rate(), 0.21)
    assert.equal(new config.ProjectConfig(undefined, 8).to_json().hidden_size, 8)
    assert.equal(new config.ProjectConfig().input_dim, 6)
  })

  test('overloads', () => {
    assert_close(make_stock().getPercentageChange(0), 0.1)
    assert_close(make_stock().getPercentageChange(0, 1), 1.0)
  })

  test('global variable is live', () => {
    const original = global_.clock_rate
    global_.clock_rate = 42
    assert.equal(global_.clock_rate, 42)
    global_.clock_rate = original
  })
})

describe('error translation', () => {
  test('std::invalid_argument becomes an Error', () => {
    assert.throws(() => new basics.NaiveClass([1], 0), { name: 'Error', message: /greater than 3/ })
    assert.throws(() => new finance.Risk([0.1, 0.2], [0.1]), { name: 'Error', message: /same length/ })
    // @ts-expect-error
    assert.throws(() => new finance.Risk([0.1, 0.2], [], 0, 'hourly'), { name: 'Error', message: /unknown frequency 'hourly'/ })
  })

  test('std::out_of_range becomes a RangeError', () => {
    assert.throws(() => make_stock().getOpen(99), RangeError)
    assert.throws(() => make_stock().getOpen(-1), RangeError)
    assert.throws(() => new data_container.Spreadsheet().cell_data(0, 0), RangeError)
  })

  test('std::runtime_error becomes an Error', () => {
    assert.throws(() => data.read_trading_data(join(temporary, 'missing.csv')), { name: 'Error', message: /Could not open file/ })
    const bad = join(temporary, 'bad.csv')
    writeFileSync(bad, 'header\n\n2020-01-01,1,2\n')
    assert.throws(() => data.read_trading_data(bad), { name: 'Error', message: /bad\.csv:3: expected 7 columns, got 3/ })
  })
})

describe('objects and ownership', () => {
  test('Stock', () => {
    const stock = make_stock()
    assert.deepEqual([stock.getSymbol(), stock.getClose(1), stock.getStockPrice()], ['A', 22, 22])
    assert.equal(new finance.Stock(['2020-01-01'], ['1'], ['1'], ['1'], ['1'], ['1'], ['B']).getSymbol(), 'B')
    assert.ok(stock.isValidDate('2020-01-02') && !stock.isValidDate('2021-01-01'))
  })

  test('a Select outlives its JavaScript objects', async () => {
    const sheet = make_sheet()
    sheet.set_selection(
      new data_container.Select_Or(
        new data_container.Select_Contains(sheet, 'name', 'hop'),
        new data_container.Select_Not(new data_container.Select_Contains(sheet, 'name', 'ipp')),
      ),
    )
    await collect_garbage()
    assert.equal(sheet.print_selection(), 'hoppity \n')
  })

  test('a Select is shared between owners', async () => {
    let first: intermediate.data_container.Spreadsheet | null = make_sheet()
    const second = make_sheet()
    const dip = new data_container.Select_Contains(first, 'name', 'dip')
    first.set_selection(dip)
    second.set_selection(new data_container.Select_And(dip, dip))
    first = null
    await collect_garbage()
    assert.equal(second.print_selection(), 'dippity \n')
    second.set_selection(null)
    assert.equal(second.print_selection(), 'flippity \ndippity \nhoppity \n')
    assert.ok(dip.select('dippity') && dip.select(second, 1) && !dip.select(second, 0))
  })

  test('Spreadsheet cells', () => {
    const sheet = make_sheet()
    sheet.set_cell_data(0, sheet.get_column_by_name('name'), '数据')
    assert.equal(sheet.cell_data(0, 0), '数据')
    assert.equal(sheet.get_column_by_name('missing'), -1)
  })

  test('abstract classes', () => {
    // @ts-expect-error
    assert.throws(() => new data_container.Select(), /abstract/)
    // @ts-expect-error
    assert.throws(() => new data_container.Select_Column(), /abstract/)
    // @ts-expect-error
    assert.throws(() => new config.PretrainedConfig(), /abstract/)
    const contains = new data_container.Select_Contains(make_sheet(), 'name', 'x')
    assert.ok(contains instanceof data_container.Select_Column && contains instanceof data_container.Select)
    assert.ok(new config.ProjectConfig() instanceof config.PretrainedConfig)
  })

  test('ProjectConfig round trip', () => {
    const saved = new config.ProjectConfig(10, 6, 3, 0.25)
    saved.model_type = 'GRU'
    saved.save_pretrained(temporary)

    const loaded = new config.ProjectConfig()
    assert.equal(loaded.from_pretrained(temporary), loaded)
    assert.deepEqual(loaded.to_json(), saved.to_json())
    assert.equal(loaded.from_json({ ...saved.to_json(), seq_length: 9 }), loaded)
    assert.equal(loaded.seq_length, 9)
    assert.throws(() => { loaded.input_dim = 1.5 }, TypeError)
  })
})

describe('runtime integration', () => {
  test('printing functions return normally', () => {
    new basics.NaiveClass([1, 2, 3], 1).show()
    assert.equal(external.understand_external_internal_linkage(1), 501)
  })

  test('the addon loads in worker threads', async () => {
    const entry = createRequire(import.meta.url).resolve('libminimal')
    const source = `
      const { parentPort, workerData } = require('node:worker_threads')
      const { finance } = require(workerData)
      parentPort.postMessage(new finance.Risk([0.5], []).return_rate())`
    const run = () =>
      new Promise<number>((resolve, reject) => {
        const worker = new Worker(source, { eval: true, workerData: entry })
        worker.once('message', resolve)
        worker.once('error', reject)
      })
    assert.deepEqual(await Promise.all([run(), run(), run()]), [0.5, 0.5, 0.5])
  })
})

async function collect_garbage() {
  const { setFlagsFromString } = await import('node:v8')
  const { runInNewContext } = await import('node:vm')
  setFlagsFromString('--expose-gc')
  runInNewContext('gc')()
  await new Promise((resolve) => setImmediate(resolve)) // finalizers run on the next tick
}
