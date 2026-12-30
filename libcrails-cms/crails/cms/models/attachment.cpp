#include "attachment.hpp"
#include <filesystem>

using namespace std;
using namespace Crails::Cms;

const std::string Attachment::scope = "attachment";
const std::string Attachment::plural_scope = "attachments";
const std::string Attachment::view = "";
const std::string Attachment::public_path = "/attachments/by-id";

void Attachment::after_destroy(Crails::Odb::Connection&)
{
  as_attachment().cleanup_files();
  get_miniature().cleanup_files();
}

void Attachment::edit(Data params)
{
  if (params["name"].exists())
    set_name(params["name"]);
  if (params["type"].exists())
    set_type(static_cast<AttachmentType>(params["type"].as<int>()));
  if (params["description"].exists())
    set_description(params["description"]);
  if (params["tags"].exists())
    set_tags(params["tags"].to_vector<std::string>());
}

void Attachment::merge_data(Data out) const
{
  out["id"] = this->get_id();
  out["name"] = this->name;
  out["type"] = this->type;
  out["description"] = this->description;
  out["mimetype"] = this->mimetype;
  out["url"] = public_path + '/' + std::to_string(this->get_id());
  out["url_alt"] = this->as_attachment().get_url();
  if (type == ImageAttachment)
  {
    const auto image = as_image();
    auto size = std::pair<std::size_t, std::size_t>(image.get_dimensions());
    const auto miniature_size = get_miniature().size();

    if (!size.first)
      size = image.size();
    out["width"] = size.first;
    out["height"] = size.second;
    out["miniature_url"] = this->get_miniature().get_url();
    out["miniature_width"] = miniature_size.first;
    out["miniature_height"] = miniature_size.second;
  }
  out["tags"].from_vector(tags);
  merge_media_data(out["media"]);
}

void Attachment::merge_media_data(Data out) const
{
  if (type == ImageAttachment)
  {
    std::vector<unsigned int> widths;

    for (const auto& variant : as_image().get_variants())
      widths.push_back(variant.width);
    out["widths"].from_vector(widths);
  }
  else if (type == VideoAttachment)
  {
    for (const auto& rendition : as_video().get_renditions())
    {
      DataTree item;

      item["size"] = rendition.size;
      item["width"] = rendition.width;
      item["format"] = rendition.format;
      item["type"] = Crails::Video::Responsive::get_rendition_mimetype(rendition.format);
      out["renditions"].push_back(item.as_data());
    }
  }
}

std::string Attachment::to_json() const
{
  DataTree out;

  merge_data(out);
  return out.to_json();
}
