# Ghidra integration

The runtime JSONL importer is the next milestone. For now, correlate records by:

- `handler.id`
- `handler.rva`
- `registers.return`
- experiment label

The existing `ApplyStarfieldAddressLibraryNames.java` importer can continue to
apply confirmed Address Library names independently.
