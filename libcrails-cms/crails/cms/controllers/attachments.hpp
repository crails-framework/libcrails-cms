#pragma once
#include "./controller.hpp"
#include "../models/attachment.hpp"
#include <filesystem>

namespace Crails::Cms
{
  template<typename TRAITS, typename SUPER>
  class AttachmentController : public SUPER
  {
    static_assert(std::is_base_of_v<Crails::Cms::Controller, SUPER>, "SUPER must inherit Crails::Cms::Controller");
  protected:
    typedef SUPER                  Super;
    typedef typename TRAITS::Model Model;
  public:
    AttachmentController(Crails::Context& context) : Super(context)
    {
    }

    void initialize()
    {
      if (require_attachment())
        Super::initialize();
    }

    // A prepared video is served as its best mp4, once there is one
    void show()
    {
      if (model->get_type() == Crails::Cms::VideoAttachment)
      {
        const auto video = model->as_video();

        for (const auto& rendition : video.get_renditions())
        {
          if (rendition.format == "mp4" && std::filesystem::exists(video.get_rendition_filepath(rendition)))
            return Super::redirect_to(video.get_rendition_url(rendition));
        }
      }
      Super::redirect_to(model->as_attachment().get_url());
    }

    // The smallest variant at least as wide as requested
    void image_variant()
    {
      if (model->get_type() != Crails::Cms::ImageAttachment)
        return Super::respond_with(Crails::HttpStatus::not_found);
      const auto image = model->as_image();
      const auto variants = image.get_variants();
      const unsigned int width = number_param("width");

      for (const auto& variant : variants)
      {
        if (variant.width >= width)
          return Super::redirect_to(image.get_variant_url(variant));
      }
      Super::redirect_to(variants.empty() ? image.get_url() : image.get_variant_url(variants.back()));
    }

    // Not found until generated: browsers then try the next <source>
    void video_rendition()
    {
      const auto video = model->as_video();
      const unsigned int size = number_param("size");
      const std::string format = Super::params["format"].template as<std::string>();

      for (const auto& rendition : video.get_renditions())
      {
        if (rendition.size == size && rendition.format == format
            && std::filesystem::exists(video.get_rendition_filepath(rendition)))
          return Super::redirect_to(video.get_rendition_url(rendition));
      }
      Super::respond_with(Crails::HttpStatus::not_found);
    }

    void poster()
    {
      const auto video = model->as_video();

      if (model->get_type() == Crails::Cms::VideoAttachment && std::filesystem::exists(video.get_poster_filepath()))
        Super::redirect_to(video.get_poster_url());
      else
        Super::respond_with(Crails::HttpStatus::not_found);
    }

    void thumbnail()
    {
      if (model->get_mimetype().find("image/") == 0)
        Super::redirect_to(model->get_miniature().get_url());
      else
        Super::respond_with(Crails::HttpStatus::not_found);
    }

  private:
    unsigned int number_param(const char* name) const
    {
      return std::atoi(Super::params[name].template as<std::string>().c_str());
    }

    bool require_attachment()
    {
      auto criteria = odb::query<Model>::id == Super::params["id"].template as<Crails::Odb::id_type>();
      
      if (Super::database.template find_one(model, criteria))
        return true;
      else
        Super::respond_with(Crails::HttpStatus::not_found);
      return false;
    }

    std::shared_ptr<Model> model;
  };
}
