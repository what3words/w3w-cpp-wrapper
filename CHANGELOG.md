# Changelog

## 1.0.0 — 2026-07-30

- Added typed coverage for all six operations in the what3words Public API OpenAPI specification.
- Added JSON response models for all operations and GeoJSON models for conversion and grid
  operations.
- Documented that the live AutoSuggest endpoints ignore `format=geojson`, so unsupported
  AutoSuggest GeoJSON methods are deliberately not exposed.
- Added complete AutoSuggest option builders.
- Added local three-word-address detection helpers and API-backed validation.
- Added one-step `Client(std::string api_key)` construction for the common case.
- Made `Square` an alias of `BoundingBox` so response squares can be reused directly in
  bounding-box requests.
- Added libcurl transport with header authentication, TLS verification, timeouts, and key-safe errors.
- Added CMake subproject and install-package support.
- Added Windows, Linux, macOS, sanitizer, and installed-consumer CI coverage.
