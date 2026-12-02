Cornish Room scene for IMD — thick-walled version

Files:
- cornish_room.obj — room and three objects
- cornish_room.mtl — material definitions

Room interior bounds:
- X: -5 .. +5
- Y: 0 .. 5
- Z: -6 .. +5
- Front wall is omitted to keep the room open for viewing.
- Left wall (X=-5): red
- Right wall (X=+5): blue
- Back wall (Z=-6): neutral
- Floor top: Y=0
- Ceiling underside: Y=5
- Wall, floor and ceiling thickness: 0.25 units

Objects:
- GlassCube: bounds X[-3.20,-1.50], Y[0,1.70], Z[-2.20,-0.50]
- ReflectiveCube: bounds X[1.15,2.95], Y[0,1.80], Z[-2.90,-1.10]
- PlasticCuboid: bounds X[-0.40,0.90], Y[0,1.60], Z[0.77,1.73]

Point light is not included in OBJ; add it in the application:
- position: (0.0, 4.65, -1.0)
- color: (1.0, 0.94, 0.82)
- intensity: start around 3.0 and tune to your lighting model
- range: 10.0

Camera suggestion:
- position: (0.0, 1.7, 4.5)
- look toward: (0.0, 1.8, -1.0)

Material note:
MTL describes the glass-like cube using opacity and optical density, and the
reflective cube using strong specular values. Actual recursive reflection and
refraction require corresponding support in the ray tracer.
