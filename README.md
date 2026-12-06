# Hole-istic Simulation

## TODO

- Wind effects
- Holes & markers
- Multiple clubs
- Compass
- Trees & Logs
- Particles
- More natural sand pits
- Grass & shaders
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
