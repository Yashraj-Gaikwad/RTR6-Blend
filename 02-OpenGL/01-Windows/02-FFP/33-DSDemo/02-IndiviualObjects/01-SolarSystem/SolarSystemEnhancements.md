Here are some creative and technically solid ideas to enhance your 3D solar system in OpenGL's Fixed Function Pipeline (FFP), building upon your current use of textures, lighting, and a skybox:

## Visual & Functional Enhancements

### 1. **Planetary Rings**
- Add Saturn’s rings (or even Jupiter/Uranus/Neptune rings) using a textured quad strip or triangle fan with alpha-blended PNG or procedurally generated ring patterns.

### 2. **Planetary Moons**
- Create one (or multiple) moons orbiting planets like Earth, Jupiter, or Saturn.
- Give each moon its own orbit, texture, and rotation.

### 3. **Animated Sun**
- Make the Sun glow:  
  - Animate an emissive texture or use colored `GL_EMISSION` changes for a "pulsing" sun.
  - Consider overlaying a transparent animated quad for a corona/glow effect.

### 4. **Atmospheric Effects**
- Add a gentle colored semi-transparent sphere around planets with atmospheres (like Earth or Venus) to simulate atmospheric scattering.

### 5. **Dynamic Lighting**
- Move or animate the light source (for example, let the Sun's light flicker or cycle color slightly).
- Use ambient, diffuse, and specular properties to better highlight planetary features.

### 6. **Improved Starscape**
- Draw twinkling stars or nebulae inside your skybox.
- Randomly fade star points in and out for a more lively background.

## User Interaction & Usability

### 7. **Planet Info Overlay**
- Show on-screen labels or context tooltips for planets when selected or hovered.
- Display real-time data: orbital speed, name, distance, etc.

### 8. **Camera Modes**
- Implement toggleable camera views:
  - Free-roam (current)
  - First-person view from a planet surface
  - "Follow planet" mode (camera orbits a selected planet)

### 9. **Planet Trails**
- Render faint trails (lines) behind moving planets to visualize their orbits.

### 10. **Zoom & Pan**
- Allow the user to zoom in/out smoothly with the mouse wheel.
- Implement smooth pan controls for more viewing flexibility.

## Extra Realism & Polish

### 11. **Improved Texturing**
- Use normal maps or bump maps (if supported) for extra surface detail (approximated in FFP with multi-texture + lighting tricks).
- Animate 'cloud' textures above planets for weather effects.

### 12. **Shadow Simulation**
- Simulate simple shadows:  
  - Planets cast shadows onto rings or moons by drawing stencil/alpha-blended polygons.
  - Drop basic dark discs where planets occlude sunlight.

### 13. **Comets & Asteroids**
- Add a few textured, animated asteroids or comets with particle tails.

### 14. **Sound Effects**
- Though not visual, adding faint background space music or per-object sound (when zoomed in) boosts immersion (handled outside of OpenGL).

## Implementation Notes (OpenGL FFP)

- **Alpha Blending:**  
  Use `glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);` for atmospheres, rings, and overlays.
- **Efficient Glow/Coronas:**  
  Billboards (textured quads always facing the camera) for the sun/corona.
- **Scene Graph:**  
  Structure hierarchical movements (sun→planet→moon).

Adding some of the above will significantly increase the beauty, realism, and interactivity of your solar system simulator! If you want code examples or further details on a particular effect or feature, let me know which one and I can provide specific guidance.