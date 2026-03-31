#pragma once
#include <string>
#include <unordered_map>
#include <memory>

struct Modded_Actor;

class TemplateDB {
public:
    TemplateDB(const std::string& template_dir);
    void LoadTemplates();
    std::shared_ptr<Modded_Actor> GetTemplate(const std::string& name) const;

private:
    std::string template_dir;
    std::unordered_map<std::string, std::shared_ptr<Modded_Actor>> templates;
};
#pragma once
