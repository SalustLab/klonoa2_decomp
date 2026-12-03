"""Every measurement is taken against the one retail revision named by its SHA-1."""

import pytest

from kl2lib.binary import BinaryError, Retail


def test_an_executable_with_another_sha1_is_refused_before_anything_is_compared(tmp_path):
    other = tmp_path / "SLUS_201.51"
    other.write_bytes(b"\x7fELF not the retail revision")
    with pytest.raises(BinaryError, match="is not the target"):
        Retail.load(other, [])
