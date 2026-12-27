#pragma once

#include "Chart.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace rhythm {

class Song {
    public:
        Song(std::string id, std::string title, std::shared_ptr<const Chart> chart) : id_(std::move(id)), title_(std::move(title)), chart_(std::move(chart))
        {
            if(id_.empty()) {
                throw std::invalid_argument("Song ID cannot be empty");
            }

            if(title_.empty()) {
                throw std::invalid_argument("Title cannot be empty");
            }

            if(!chart_) {
                throw std::invalid_argument("Song must have a chart");
            }
        }

        const std::string& id() const noexcept
        {
            return id_;
        }
        
        const std::string& title() const noexcept
        {
            return title_;
        }

        const Chart& chart() const noexcept
        {
            return  *chart_;
        }

    private:
        std::string id_;
        std::string title_;
        std::shared_ptr<const Chart> chart_;
};

} // namespace rhythm