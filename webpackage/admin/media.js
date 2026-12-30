// Stored content refers to attachments by their id: `/attachments/by-id/12`.
// The server redirects from there to the size being requested.

// Remembers the widths of a picked image within its URL, which the server ignores
export function imageUrl(file) {
  const widths = file.media?.widths;

  return widths?.length ? `${file.url}#w=${widths.join(",")}` : file.url;
}

export function imageAttributes(file) {
  const widths = file.media?.widths;

  if (!widths?.length)
    return {};
  const largest = widths[widths.length - 1];

  return {
    srcset: widths.map(width => `${file.url}/w/${width} ${width}w`).join(", "),
    sizes: `(min-width: ${largest}px) ${largest}px, 100vw`
  };
}

// Sets `src`, `srcset` and `sizes` of an <img> from a URL returned by imageUrl
export function setImageSource(image, value) {
  const [url, fragment] = value.split("#w=");
  const widths = fragment ? fragment.split(",").map(Number) : [];
  const attributes = imageAttributes({ url: url, media: { widths: widths } });

  image.setAttribute("src", value);
  for (let name of ["srcset", "sizes"]) {
    if (attributes[name])
      image.setAttribute(name, attributes[name]);
    else
      image.removeAttribute(name);
  }
}

// The <source> elements of a video: every rendition, then the original as a fallback
export function videoSources(document, file) {
  const container = document.createElement("video");
  const renditions = file.media?.renditions || [];
  const append = attributes => {
    const source = document.createElement("source");

    for (let name in attributes)
      source.setAttribute(name, attributes[name]);
    source.dataset.name = file.name;
    container.appendChild(source);
  };

  renditions.forEach((rendition, i) => {
    const smaller = renditions[i + 1];
    const attributes = { src: `${file.url}/v/${rendition.size}/${rendition.format}`, type: rendition.type };

    if (smaller && smaller.format == rendition.format)
      attributes.media = `(min-width: ${smaller.width + 1}px)`;
    append(attributes);
  });
  append(renditions.length ? { src: file.url } : { src: file.url, type: file.mimetype });
  return container.innerHTML;
}
