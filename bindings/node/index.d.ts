/**
 * TypeScript bindings for the libminimal C++ library.
 *
 * Namespaces, classes and functions carry the same names as in C++.
 *
 * Wrong argument types throw a TypeError, std::out_of_range becomes a
 * RangeError, and every other C++ exception becomes an Error.
 */

/** A list of numbers. Float64Array avoids converting every element separately. */
type Series = readonly number[] | Float64Array

export namespace basics {
  function add(a: number, b: number): number
  /** Return true if a equals b. */
  function check_anormaly(a: number, b: number): boolean
  /** Return [a + b, a - b]. */
  function try_ouptut_is_tuple(a: number, b: number): [number, number]

  class NaiveClass {
    #private
    constructor()
    /** Throws if a_double_vector has fewer than 3 elements. */
    constructor(a_double_vector: Series, a_int_var: number)
    show(): void
  }
}

export namespace external {
  function understand_external_internal_linkage(a: number): number
}

/** The C++ namespace libminimal::global (`global` is a keyword in Python). */
export namespace global_ {
  let clock_rate: number
}

export namespace utility {
  /** Multiply every element of tensor by number. */
  function vector2vector(tensor: Series, number: number): number[]
}

export namespace finance {
  type Frequency = 'daily' | 'weekly' | 'monthly' | 'yearly'

  interface Performance {
    return_rate: number
    annual_return: number
    volatility: number
    annual_volatility: number
    max_drawdown: number
    benchmark_return_rate: number
    benchmark_annual_return: number
    benchmark_volatility: number
    benchmark_annual_volatility: number
    excess_return: number
    excess_annual_return: number
    excess_annual_volatility: number
    excess_max_drawdown: number
    win_rate: number
  }

  class Risk {
    #private
    /**
     * @param benchmark_returns must be empty or as long as returns
     * @param risk_free_rate defaults to 0
     * @param frequency defaults to 'daily'
     */
    constructor(returns: Series, benchmark_returns: Series, risk_free_rate?: number, frequency?: Frequency)
    return_rate(): number
    benchmark_return(): number
    annual_return(): number
    benchmark_annual_return(): number
    volatility(): number
    benchmark_volatility(): number
    max_drawdown(): number
    all_performance(): Performance
    excess_return(): number
    excess_annual_return(): number
    excess_volatility(): number
    excess_max_drawdown(): number
    calculate_mean(v: Series): number
    calculate_variance(v: Series): number
    calculate_max_drawdown(price: Series): number
    returns_to_price(v: Series): number[]
  }

  class Stock {
    #private
    constructor(
      date: readonly string[],
      open: readonly string[],
      high: readonly string[],
      low: readonly string[],
      close: readonly string[],
      volume: readonly string[],
      symbol: readonly string[],
    )
    getStockPrice(): number
    isValidDate(date: string): boolean
    isValidSymbol(symbol: string): boolean
    getDate(day: number): string
    getOpen(day: number): number
    getHigh(day: number): number
    getLow(day: number): number
    getClose(day: number): number
    getVolume(day: number): number
    printStockInformation(day: number): void
    /** Change from the close of day1 to the close of day2. */
    getPercentageChange(day1: number, day2: number): number
    /** Change from open to close within one day. */
    getPercentageChange(day: number): number
    getSymbol(): string
  }
}

export namespace intermediate {
  namespace config {
    interface ProjectConfigJson {
      model_type: string
      input_dim: number
      hidden_size: number
      num_layers: number
      dropout: number
      seq_length: number
      min_epochs: number
      max_epochs: number
    }

    abstract class PretrainedConfig {
      abstract to_json(): object
      /** Update in place and return this. */
      abstract from_json(config_json: object): this
      /** Write pretrained_config.json into an existing directory. */
      abstract save_pretrained(save_directory: string): void
      /** Load pretrained_config.json in place and return this. */
      abstract from_pretrained(save_directory: string): this
    }

    class ProjectConfig extends PretrainedConfig {
      #private
      model_type: string
      input_dim: number
      hidden_size: number
      num_layers: number
      dropout: number
      seq_length: number
      min_epochs: number
      max_epochs: number
      /** Defaults: input_dim = 6, hidden_size = 64, num_layers = 2, dropout = 0 */
      constructor(input_dim?: number, hidden_size?: number, num_layers?: number, dropout?: number)
      to_json(): ProjectConfigJson
      from_json(config_json: ProjectConfigJson): this
      save_pretrained(save_directory: string): void
      from_pretrained(save_directory: string): this
    }
  }

  namespace data {
    type Row = [open: number, high: number, low: number, close: number, adj_close: number, volume: number]

    /**
     * Return the rows by date. Throws an Error with the file and line number if
     * the file cannot be read or parsed.
     *
     * Blocks the event loop while reading; use a worker thread for large files.
     */
    function read_trading_data(file_path: string): Record<string, Row>
  }

  namespace data_container {
    class Spreadsheet {
      #private
      constructor()
      cell_data(row: number, column: number): string
      set_cell_data(row: number, column: number, value: string): void
      /** Pass null to select every row again. */
      set_selection(new_select: Select | null): void
      /** Return what the C++ version writes to its output stream. */
      print_selection(): string
      clear(): void
      set_column_names(names: readonly string[]): void
      add_row(row_data: readonly string[]): void
      /** Return -1 if there is no such column. */
      get_column_by_name(name: string): number
    }

    abstract class Select {
      // Makes the type nominal: only the classes below are accepted by the
      // native code, not any object that happens to have a select() method.
      #private
      protected constructor()
      select(sheet: Spreadsheet, row: number): boolean
    }

    abstract class Select_Column extends Select {
      protected constructor()
      select(sheet: Spreadsheet, row: number): boolean
      select(s: string): boolean
    }

    class Select_Contains extends Select_Column {
      constructor(sheet: Spreadsheet, colNam: string, sstr: string)
    }

    class Select_Not extends Select {
      constructor(operand: Select)
    }

    class Select_And extends Select {
      constructor(var1: Select, var2: Select)
    }

    class Select_Or extends Select {
      constructor(var1: Select, var2: Select)
    }
  }
}
