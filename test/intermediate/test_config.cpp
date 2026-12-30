#include <gtest/gtest.h>
#include <stdexcept>
#include <libminimal/libminimal.h>

using libminimal::intermediate::config::ProjectConfig;

TEST(ProjectConfig, SaveAndLoadRoundTrip) {
    ProjectConfig saved(10, 6, 3, 0.25);
    saved.model_type = "GRU";
    saved.save_pretrained(".");

    ProjectConfig loaded;
    loaded.from_pretrained(".");
    EXPECT_EQ(loaded.to_json(), saved.to_json());
}

TEST(ProjectConfig, ReportsUnusableDirectory) {
    ProjectConfig config;
    EXPECT_THROW(config.save_pretrained("does/not/exist"), std::runtime_error);
    EXPECT_THROW(config.from_pretrained("does/not/exist"), std::runtime_error);
}
