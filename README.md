# Hole-istic Simulation

## TODO

- Holes & markers
- Stats
    - Yards, curve, arc height, speed
- Trees & Logs
- Particles
- Flag?
- More natural sand pits
- Lakes & shaders
- Ball trail

## AI Use

- `res/`
    - `shaders/`
- `src/`
    - `assets/`
        - `Texture3D.{hpp,cpp}`
    - `generators/`
        - `TerrainGenerator.hpp`
            - All the triangle cutting logic: `cut`, `split`, `edgeCut`, `emit`
    - `interface/`
    - `shaders/`
