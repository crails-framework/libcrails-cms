import GridComponentEditor from "./grid_component_editor.js";

export default class extends GridComponentEditor() {
  constructor(parent, element, components) {
    if (!element)
      element = parent.document.createElement("video");
    super(parent, element, components);
  }

  get translationGroup() {
    return "video";
  }

  initializeProperties() {
    this.properties.sources  = { type: "video-sources", target: this, attribute: "sources" };
    this.properties.poster   = { type: "image",  target: this.video,  attribute: "poster" };
    this.properties.controls = { type: "bool",   target: this.video,  attribute: "controls" };
    this.properties.autoplay = { type: "bool",   target: this.video,  attribute: "autoplay" };
    this.properties.loop     = { type: "bool",   target: this.video,  attribute: "loop" };
    this.properties.muted    = { type: "bool",   target: this,        attribute: "muted" };
    this.properties.inline   = { type: "bool",   target: this.video,  attribute: "playsInline" };
    this.properties.noPnP    = { type: "bool",   target: this.video,  attribute: "disablePictureInPicture" };
    super.initializeProperties();
  }

  bindElements() {
    this.video = this.root.tagName == "VIDEO" ? this.root : this.root.querySelector("video");
    super.bindElements();
  }

  // The value is the markup of the <source> elements
  set sources(value) {
    this.video.innerHTML = value || "";
    this.video.load();
  }

  get sources() {
    return this.video.innerHTML.replace(/\n\s*/g, ""); // a text input drops newlines
  }

  get muted() {
    return this.video.hasAttribute("muted");
  }

  set muted(value) {
    if (value)
      this.video.setAttribute("muted", "");
    else
      this.video.removeAttribute("muted");
  }
}
