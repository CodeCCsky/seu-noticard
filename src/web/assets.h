#pragma once

namespace nc {
namespace web {
namespace assets {

const char* index_html();
const char* app_css();
const char* app_js();
const char* mock_items();  // 临时：/api/items 返回 web/mock.json

}  // namespace assets
}  // namespace web
}  // namespace nc
