import * as Turbo from "@hotwired/turbo";
import {onPageLoad, onPageTeardown} from "./admin/page_lifecycle.js";
import {createUppy, createUppyUpdater} from "./admin/uppy.js";
import {adminCKEditor} from "./admin/ckeditor.js";
import {adminCKEditorButton} from "./admin/ckeditor_dialog.js";
import {CKEditorExports} from "./admin/ckeditor_exports.js";
import TomSelect from "tom-select/dist/js/tom-select.base.js";
import previewPost from "./admin/preview.js";
import ProudCmsDialog from "./admin/dialog.js";
import ProudCmsPicker from "./admin/file_picker.js";
import filePickerField from "./admin/file_picker_field.js";
import imagePickerField from "./admin/image_picker_field.js";
import audioPickerField from "./admin/audio_picker_field.js";
import createSelectField from "./admin/selectField.js";
import DirtyForm from "./admin/dirty_form.js";
import VersionPicker from "./admin/version_picker.js";
import SortableRelationshipTable from "./admin/sortable_relationship.js";
import HtmlTextArea from "./admin/html_textarea.js";
import {initializeHighlight} from "./admin/html_textarea.js";
import UrlPickerDialog from "./admin/url_picker.js";
import MultiplePictureInput from "./admin/page_editor/multiple_picture_input.js";
import {imageUrl, imageAttributes, setImageSource, videoSources} from "./admin/media.js";
import MenuEditor from "javascript-menu-editor";
import indentjs from "indent.js";
import initializeTranslatableInputs from "./admin/i18n_cms_input.js";
import waitFor from "./admin/wait_for.js";
import "./admin/plugin_index.js";

window.createUppy = createUppy;
window.createUppyUpdater = createUppyUpdater;
window.proudcmsAdminCKEditor = adminCKEditor;
window.CKEditorExports = CKEditorExports;
window.previewPost = previewPost;
window.createSelectField = createSelectField;

import Style from "./style.js";
window.Style = Style;
import i18n from "./i18n.js";
window.i18n = i18n;

import LayoutEditor from "./admin/page_editor/layout_editor.js";
import SettingsComponent from "./admin/page_editor/settings_component.js";
import ComponentEditor from "./admin/page_editor/component_editor.js";
import NestedComponentEditor from "./admin/page_editor/nested_component_editor.js";
import FooterComponentEditor from "./admin/page_editor/footer_component_editor.js";
import GridComponentEditor from "./admin/page_editor/grid_component_editor.js";
import SliderComponentEditor from "./admin/page_editor/slider_component_editor.js";
import BackgroundComponentEditor from "./admin/page_editor/background_component_editor.js";
import ImageComponentEditor from "./admin/page_editor/image_component_editor.js";
import VideoComponentEditor from "./admin/page_editor/video_component_editor.js";
import ListComponentEditor from "./admin/page_editor/list_component_editor.js";
import InjectedComponentEditor from "./admin/page_editor/injected_component_editor.js";
import SocialComponentEditor from "./admin/page_editor/social_footer_component_editor.js";
import HtmlComponentEditor from "./admin/page_editor/html_component_editor.js";
import CreatePageEditor from "./admin/page_editor.js";
import DefaultControlMenu from "./admin/page_editor/component_controls.js";

window.PageEditor = {
  "create": CreatePageEditor,
  "LayoutEditor": LayoutEditor,
  "SettingsComponent": SettingsComponent,
  "ComponentEditor": ComponentEditor,
  "NestedComponentEditor": NestedComponentEditor,
  "FooterComponentEditor": FooterComponentEditor,
  "GridComponentEditor": GridComponentEditor,
  "SliderComponentEditor": SliderComponentEditor,
  "BackgroundComponentEditor": BackgroundComponentEditor,
  "ImageComponentEditor": ImageComponentEditor,
  "VideoComponentEditor": VideoComponentEditor,
  "ListComponentEditor": ListComponentEditor,
  "InjectedComponentEditor": InjectedComponentEditor,
  "SocialComponentEditor": SocialComponentEditor,
  "HtmlComponentEditor": HtmlComponentEditor,
  "DefaultControlMenu": DefaultControlMenu
};

import ContentTools from "ContentTools";
import ImageContentTools from "./admin/page_editor/content_tools/image.js";
import FontContentTools from "./admin/page_editor/content_tools/font.js";
import overloadCtPropertiesDialog from "./admin/page_editor/ct_properties_dialog.js";
import overloadCtHistory from "./admin/page_editor/content_tools/history.js";

window.initializeContentTools = function(iframe) {
  const ContentTools = iframe.contentWindow.Cms.ContentTools;
  const fontToolClass = FontContentTools(iframe);

  overloadCtPropertiesDialog(ContentTools);
  ContentTools.IMAGE_UPLOADER = ImageContentTools;
  ContentTools.ToolShelf._tools.heading.tagName = 'h2';
  ContentTools.ToolShelf._tools.subheading.tagName = 'h3';
  ContentTools.History = overloadCtHistory(iframe);
  ContentTools.DEFAULT_TOOLS[0].push("align-justify");
  new fontToolClass();
  iframe.contentWindow.Cms.initializers.Hljs();
  if (window.Cms.PageEditor.stylePalette)
    ContentTools.StylePalette.add(window.Cms.PageEditor.stylePalette);
};

window.ProudCmsDialog = ProudCmsDialog;
window.ProudCmsPicker = ProudCmsPicker;

function createHtmlEditor(elementOrName) {
  const element = typeof elementOrName == "string"
    ? document.querySelector(`textarea[name='${elementOrName}']`)
    : elementOrName;
  const instance = new HtmlTextArea(element);
  instance.replaceTextArea();
  return instance;
}

window.Cms = {
  ContentTools:    ContentTools,
  CKEditor:        CKEditorExports,
  HtmlTextArea:    HtmlTextArea,
  Dialog:          ProudCmsDialog,
  PickerDialog:    ProudCmsPicker,
  UrlPickerDialog: UrlPickerDialog,
  PageEditor:      PageEditor,
  MenuEditor:      MenuEditor,
  TomSelect:       TomSelect,
  DirtyForm:       DirtyForm,
  VersionPicker:   VersionPicker,
  Style:           Style,
  i18n:            i18n,
  indentjs:        indentjs,
  onPageLoad:      onPageLoad,
  onPageTeardown:  onPageTeardown,
  waitFor:         waitFor,
  inputs: {
    MultiplePictureInput: MultiplePictureInput,
  },
  media: { imageUrl, imageAttributes, setImageSource, videoSources },
  initializers: {
    ContentTools:   initializeContentTools,
    Hljs:           initializeHighlight,
    HtmlEditor:     createHtmlEditor,
    CKEditor:       adminCKEditor,
    CKEditorButton: adminCKEditorButton,
    Uppy:           createUppy,
    UppyUpdater:    createUppyUpdater
  }
};

function initialize() {
  const mainForm = document.getElementById("main-form");

  Turbo.config.drive.progressBarDelay = 0;
  Turbo.cache.exemptPageFromCache();
  if (mainForm) {
    i18n.ready.then(function() { window.mainFormWatcher = new DirtyForm(mainForm); });
  }
  Promise.all([Style.ready, i18n.ready]).then(function() {
    for (let formGroup of document.querySelectorAll(".file-form-group")) {
      filePickerField(formGroup);
    }
    for (let formGroup of document.querySelectorAll(".thumbnail-form-group")) {
      imagePickerField(formGroup, "miniature_url");
    }
    for (let formGroup of document.querySelectorAll(".audio-form-group")) {
      audioPickerField(formGroup);
    }
  });
  VersionPicker.loadFromElements("[data-version-picker]");
  createSelectField("#tagPicker");
  createSelectField("#userGroupPicker");
  SortableRelationshipTable.loadFromElements("table.sortable-relationship");
  if (window.tr_locales != undefined)
    window.translatableInputs = initializeTranslatableInputs();
  if (typeof crailscms_on_content_loaded != "undefined")
    crailscms_on_content_loaded(document);
}

function destroyQuietly(target, ...methods) {
  const method = methods.find(name => target && typeof target[name] == "function");

  try {
    const result = method ? target[method]() : null;
    if (result && result.catch) result.catch(() => {});
  } catch (error) {
    console.warn("teardown:", error);
  }
}

function teardownPage() {
  try {
    if (typeof crailscms_on_content_unload != "undefined")
      crailscms_on_content_unload(document);
  } catch (err) {
    console.warn("teardown:", error);
  }
  if (window.mainFormWatcher) {
    window.mainFormWatcher.disconnect();
    delete window.mainFormWatcher;
  }
  if (window.ckeditors) {
    window.ckeditors.forEach(editor => {
      const textarea = editor.sourceElement;
      if (textarea)
        textarea.value = editor.getData();
      editor.destroy().catch(error => console.error(error));
    });
    window.ckeditors = [];
  }
  if (window.uppy) {
    destroyQuietly(window.uppy, "destroy", "close");
    delete window.uppy;
  }
  SortableRelationshipTable.unloadAll();
  delete window.pageEditor;
  delete window.picker;
  delete window.translatableInputs;
}

onPageLoad(initialize);
onPageTeardown(teardownPage);
