# Hand-made Blender scenes

`short.py blender` draws any film by itself. These scripts show how far one goes by hand: own materials, sea, clouds, light. Copy, read, borrow.

- `ship.cpp`: the ship, the captain and the lamps, as a film to take the shapes from. `short.py blender ship.cpp 0` writes them to `out/ship/blender/data`.
- `storm.py`: the whole storm in Blender. `blender -b --factory-startup -P storm.py -- <data> out.png --shot outside` (from outside) or `ondeck` (on deck).
- `giant_wave.py`: works out the giant wave and writes the files of `../storm_data` for `../storm.cpp`. Same call, a folder in place of the picture, once for each shot.
- `dragon.py`: the dragon with fire as a real cloud (OpenVDB), made for the shapes of an earlier `dragon.cpp`.
