from typing import Any

from typing_extensions import Self

class PretrainedConfig:
    """Abstract base class, cannot be instantiated."""

    def to_json(self) -> dict[str, Any]: ...
    def from_json(self, config_json: dict[str, Any]) -> Self:
        """Update in place and return self."""

    def save_pretrained(self, save_directory: str) -> None:
        """Write pretrained_config.json into an existing directory."""

    def from_pretrained(self, save_directory: str) -> Self:
        """Load pretrained_config.json in place and return self."""

class ProjectConfig(PretrainedConfig):
    model_type: str
    input_dim: int
    hidden_size: int
    num_layers: int
    dropout: float
    seq_length: int
    min_epochs: int
    max_epochs: int

    def __init__(
        self, input_dim: int = 6, hidden_size: int = 64, num_layers: int = 2, dropout: float = 0.0
    ) -> None: ...
