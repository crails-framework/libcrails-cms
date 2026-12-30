#pragma once
#include "resource.hpp"
#include "../../attachment_processing.hpp"
#include <crails/logger.hpp>
#include <thread>

namespace Crails::Cms
{
  template<typename TRAITS, typename SUPER>
  class AdminAttachmentController : public AdminResourceController<TRAITS, Crails::Cms::Attachment, SUPER>
  {
    typedef AdminResourceController<TRAITS, Crails::Cms::Attachment, SUPER> Super;
    typedef typename TRAITS::Model      Model;
    typedef typename TRAITS::TagModel   Tag;
    typedef typename TRAITS::IndexModel IndexModel;
    std::pair<unsigned int, unsigned int> miniature_size;

    std::string get_view_scope() const override { return "attachments"; }
  public:
    AdminAttachmentController(Crails::Context& context) : Super(context), miniature_size(256, 256)
    {
      Super::vars["page_title"] = i18n::t("admin.menu.files");
      Super::vars["page_subtitle"] = i18n::t("admin.attachments-subtitle");
    }

    void index()
    {
      Super::vars["tag_options"] = Model().template collect_tags<Tag>(Super::database, true);
      Super::vars["tag"] = Super::params["tag"].template defaults_to<std::string>("");
      Super::index();
    }

    void create()
    {
      const auto& files = Super::params.get_files();
      DataTree output;

      logger << Logger::Debug << "AdminAttachmentController: create has been called" << Logger::endl;
      if (files.size() > 0)
      {
        for (const auto& file : files)
        {
          Model model;
          auto file_id = std::to_string(model.get_id());
          Data file_data = output["files"][file_id];

          if (Super::params["tags"].exists())
          {
            TagList tag_list(Super::params["tags"].template as<std::string>());
            model.set_tags(tag_list.to_vector());
          }
          model.edit(file_data);
          upload_to(model, file);
          model.merge_data(file_data);
        }
        output["csrf-token"] = Super::session["csrf-token"].template as<std::string>();
        Super::render(Super::JSON, output);
      }
      else
      {
        logger << Logger::Debug << "AdminAttachmentController: no files were sent" << Logger::endl;
        Super::respond_with(Crails::HttpStatus::bad_request);
      }
    }

    void update()
    {
      std::shared_ptr<Model> model = Super::require_resource();

      if (model)
      {
        model->edit(Super::params[Crails::Cms::Attachment::scope]);
        Super::database.save(*model);
        Super::flash["info"] = i18n::t("admin.flash.resource-updated");
        Super::redirect_to(Super::get_url_for(*model));
      }
    }

    void reupload()
    {
      std::shared_ptr<Model> model = Super::require_resource();

      if (model)
      {
        auto list = Super::params.get_files();

        if (list.size() == 1)
        {
          upload_to(*model, *list.begin());
          render_editor(*model);
        }
        else
          Super::respond_with(Crails::HttpStatus::bad_request);
      }
    }

    void upload_to(Model& model, const Crails::Params::File& file)
    {
      Crails::Attachment attachment = model.as_attachment();

      attachment.use_uploaded_file(&file);
      model.set_name(file.name);
      model.set_mimetype(file.mimetype);
      model.set_resource(attachment);
      model.set_processing(false);
      if (file.mimetype.find("image/") == 0)
      {
        auto image = model.as_image();

        if (image.prepare_variants(image_variant_widths()))
          model.set_resource(image);
        auto miniature = model.as_image()
          .cropped(miniature_size.first, miniature_size.second, Crails::BasicImage::PreserveAspectRatio);
        model.set_type(Crails::Cms::ImageAttachment);
        model.set_miniature(miniature);
      }
      else if (file.mimetype.find("audio/") == 0)
      {
        model.set_type(Crails::Cms::AudioAttachment);
        model.set_processing(!is_acceptable_audio_format(file.mimetype));
      }
      else if (file.mimetype.find("video/") == 0)
      {
        model.set_type(Crails::Cms::VideoAttachment);
        model.set_processing(prepare_video(model));
      }
      Super::database.save(model);
      if (model.get_processing() || (model.get_type() == Crails::Cms::ImageAttachment && !model.as_image().get_variants().empty()))
      {
        Super::database.commit(); // the thread must find it
        process_media(model);
      }
    }

    virtual std::vector<unsigned int> image_variant_widths() const
    {
      return Crails::Image::Responsive::default_variant_widths;
    }

    virtual std::vector<unsigned int> video_rendition_sizes() const
    {
      return Crails::Video::Responsive::default_rendition_sizes;
    }

    virtual std::vector<std::string> video_rendition_formats() const
    {
      return Crails::Video::Responsive::default_rendition_formats;
    }

    virtual std::vector<std::string_view> get_acceptable_audio_formats() const
    {
      return std::vector<std::string_view>{"audio/mpeg", "audio/mp3"};
    }

    // Override to queue a task calling Crails::Cms::process_attachment<Model>(id) instead
    virtual void process_media(const Model& model)
    {
      const Crails::Odb::id_type id = model.get_id();

      // The thread outlives the request: it keeps the request's choice of database
      const auto resolver = Super::database.database_name_resolver;

      Super::start_thread([id, resolver]() { Crails::Cms::process_attachment<Model>(id, resolver); });
    }

  private:
    bool is_acceptable_audio_format(const std::string& mimetype) const
    {
      const auto formats = get_acceptable_audio_formats();

      return std::find(formats.begin(), formats.end(), mimetype) != formats.end();
    }

    // Returns false for a video which cannot have renditions: it is served as uploaded
    bool prepare_video(Model& model) const
    {
      auto video = model.as_video();

      try
      {
        if (video.prepare_renditions(video_rendition_sizes(), video_rendition_formats()))
        {
          model.set_resource(video);
          return true;
        }
      }
      catch (const std::exception& error)
      {
        logger << Logger::Error << "AdminAttachmentController: " << video << ": " << error.what() << Logger::endl;
      }
      return false;
    }

  public:
    void new_()
    {
      Super::vars["page_subtitle"] = i18n::t("admin.new-attachment");
      Super::vars["tag_options"] = Model().template collect_tags<Tag>(Super::database);
      Super::render("admin/attachments/new");
    }

    void show_reupload()
    {
      std::shared_ptr<Model> model = Super::require_resource();

      if (model)
      {
        Super::vars["page_subtitle"] = i18n::t("admin.reupload");
        Super::vars["model"] = reinterpret_cast<const Crails::Cms::Attachment*>(model.get());
        Super::render("admin/attachments/reupload");
      }
    }

    void destroy()
    {
      std::shared_ptr<Model> model = Super::require_resource();

      if (model)
      {
        Super::database.destroy(*model);
        Super::redirect_to(Super::get_url());
      }
    }

  protected:
    virtual odb::query<Model> make_index_query() const
    {
      return Model::template make_index_query<odb::query<Model>>(Super::params.as_data());
    }

    void render_editor(Model& model) override
    {
      Super::vars["tag_options"] = model.template collect_tags<Tag>(Super::database);
      Super::render_editor(model);
    }
  };
}
