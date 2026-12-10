ANNA PHOTO HOLOGRAM — DG OS NEBULA

Launch from the ANNA – Photo Hologram desktop entry.
The service binds only to 127.0.0.1:8765.

OpenAI setup:
  mkdir -p ~/.config/nebula-anna
  printf '%s' 'YOUR_OPENAI_API_KEY' > ~/.config/nebula-anna/api-key
  chmod 600 ~/.config/nebula-anna/api-key

Never put the API key in the browser or commit it to Git.
The source photo is held in memory and is not written to disk by this service.
The photo is sent to OpenAI Images API /v1/images/edits to create the requested outfit and holographic appearance.
Generated PNGs are stored in ~/.local/share/nebula-anna/avatars; the service keeps the latest 12.
The generated result is a 2D image, not a rigged/animated 3D model.
The image model attempts to preserve facial identity, but exact identity matching cannot be guaranteed.
