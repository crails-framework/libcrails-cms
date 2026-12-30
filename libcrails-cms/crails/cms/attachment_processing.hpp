#pragma once
#include "models/attachment.hpp"
#include <crails/audiofile.hpp>
#include <crails/logger.hpp>
#include <crails/odb/connection.hpp>
#include <mutex>

namespace Crails::Cms
{
  // Generates what an upload still lacks: image variants, video renditions, or the conversion of an audio file. Slow, and safe to run again.
  template<typename MODEL>
  void process_attachment(Crails::Odb::id_type id, std::function<std::string_view(std::string_view)> database_name_resolver = {})
  {
    const auto find = [id, &database_name_resolver](Crails::Odb::Connection& database, std::shared_ptr<MODEL>& model)
    {
      database.database_name_resolver = database_name_resolver;
      database.rollback_on_destruction = false;
      return database.find_one(model, odb::query<MODEL>::id == id);
    };

    try
    {
      std::shared_ptr<MODEL> model;
      {
        Crails::Odb::Connection database;
        if (!find(database, model))
          return ;
      }
      const std::string resource = model->get_resource();
      std::string result = resource, mimetype = model->get_mimetype();

      logger << Logger::Info << "Processing attachment " << id << Logger::endl;
      if (model->get_type() == ImageAttachment)
      {
        static std::mutex one_at_a_time;
        std::lock_guard<std::mutex> lock(one_at_a_time);

        model->as_image().generate_variants();
      }
      else if (model->get_type() == VideoAttachment)
      {
        auto video = model->as_video();
        video.generate_renditions();
      }
      else if (model->get_type() == AudioAttachment && model->get_processing())
      {
        Crails::AudioFile source(resource);
        Crails::AudioFile target = source.as_format(Crails::AudioFile::Mp3Format);

        source.link_to(target);
        result = target;
        mimetype = target.get_mimetype();
      }

      // It may have been edited, deleted or uploaded again in the meantime
      Crails::Odb::Connection database;
      std::shared_ptr<MODEL> current;

      if (find(database, current) && current->get_resource() == resource && current->get_processing())
      {
        current->set_resource(result);
        current->set_mimetype(mimetype);
        current->set_processing(false);
        database.save(*current);
      }
      database.commit();
      logger << Logger::Info << "Done processing attachment " << id << Logger::endl;
    }
    catch (const std::exception& error)
    {
      logger << Logger::Error << "Failed to process attachment " << id << ": " << error.what() << Logger::endl;
    }
  }
}
