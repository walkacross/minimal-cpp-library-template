def read_trading_data(file_path: str) -> dict[str, tuple[float, float, float, float, float, float]]:
    """
    Return {date: (open, high, low, close, adj_close, volume)}.

    Raises RuntimeError with the file and line number if the file cannot be read or parsed.
    """
