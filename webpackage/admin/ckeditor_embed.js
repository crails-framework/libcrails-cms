import Plugin from '@ckeditor/ckeditor5-core/src/plugin';
import ButtonView from '@ckeditor/ckeditor5-ui/src/button/buttonview';
import CmsPicker from "./file_picker.js";
import toolbarIcon from './icons/picture.svg';
import i18n from "../i18n.js";
import {imageAttributes} from "./media.js";

export default class extends Plugin {
  static toolName = "cmsPictureEmbed";

  init() {
    const editor = this.editor;
    editor.ui.componentFactory.add(this.constructor.toolName, this.createButton.bind(this));
    i18n.ready.then(() => { this.title = i18n.t("admin.image-library"); });
    this.mimetype = "image/*";
  }

  createButton() {
    const button = new ButtonView();
    button.set({ label: "Image", icon: toolbarIcon });
    i18n.ready.then(function() {
      button.set({label: i18n.t("admin.image-library"), icon: toolbarIcon });
    });
    button.on("execute", this.buttonClicked.bind(this));
    return button;
  }

  buttonClicked() {
    const editor = this.editor;
    editor.model.change(writer => {
      new CmsPicker(this).open();
    });
  }

  filePicked(file) {
    console.log("File picked", file);
    const source = { src: file.url, ...imageAttributes(file) };

    if (source.srcset) {
      delete source.sizes; // CKEditor writes its own
      source.width = file.width;
      source.height = file.height;
    }
    this.editor.execute("insertImage", { source: source });
  }
}
