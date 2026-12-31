#include "gtest/gtest.h"

#include <string>
#include <vector>

#include "FakeCanvas.h"

#include "bul/Theme.h"
#include "bul/Widget.h"

namespace {

[[nodiscard]] bul::Theme testTheme() {
    bul::Theme theme = bul::Theme::neutral();
    theme.fontScale  = 1.f;
    return theme;
}

[[nodiscard]] bool hasText(bul::test::FakeCanvas const& canvas, std::string_view text) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == text) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bul::test::FakeCanvas::Text const* findText(bul::test::FakeCanvas const& canvas, std::string_view text) {
    for (auto const& entry : canvas.texts) {
        if (entry.value == text) {
            return &entry;
        }
    }
    return nullptr;
}

[[nodiscard]] bul::Point centerOf(bul::Rect const& rect) noexcept { return {rect.x + rect.width / 2.f, rect.y + rect.height / 2.f}; }

} // namespace

TEST(MessageBox, LayoutCentresTheDialogAtTheMiddle) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();
    bul::MessageBoxOptions options;
    options.title   = "Title";
    options.message = "Are you sure?";

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    bul::Rect const dialog = box.dialogRect();
    EXPECT_NEAR(dialog.x + dialog.width / 2.f, 320.f, 0.01f);
    EXPECT_NEAR(dialog.y + dialog.height / 2.f, 180.f, 0.01f);
    EXPECT_GE(dialog.width, 240.f);
    EXPECT_LE(dialog.width, 360.f);
    EXPECT_GT(dialog.height, 40.f);
    EXPECT_GT(box.confirmRect().width, 0.f);
    EXPECT_EQ(box.cancelRect().width, 0.f); // no cancel button by default
    EXPECT_EQ(box.inputRect().width, 0.f);
    EXPECT_GT(box.closeRect().width, 0.f);
}

TEST(MessageBox, PaintsTitleMessageIconAndButtons) {
    bul::test::FakeCanvas  canvas;
    bul::Theme const       theme = testTheme();
    bul::MessageBoxOptions options;
    options.title              = "Heads up";
    options.message            = "Delete the file?";
    options.type               = bul::MessageBoxType::Warning;
    options.showCancelButton   = true;
    options.cancelButtonText   = "Cancel";
    options.confirmButtonText  = "OK";

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    box.paint(canvas, theme);

    EXPECT_TRUE(hasText(canvas, "Heads up"));
    EXPECT_TRUE(hasText(canvas, "Delete the file?"));
    EXPECT_TRUE(hasText(canvas, "Cancel"));
    EXPECT_TRUE(hasText(canvas, "OK"));
    bool warningFill = false;
    for (auto const& fill : canvas.fills) {
        if (fill.color == bul::Rgba::fromRgb(0xE6A23C)) {
            warningFill = true;
        }
    }
    EXPECT_TRUE(warningFill);
}

TEST(MessageBox, ConfirmButtonRequestsConfirm) {
    bul::test::FakeCanvas  canvas;
    bul::Theme const       theme = testTheme();
    bul::MessageBoxOptions options;
    options.message = "Go?";

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    ASSERT_GT(box.confirmRect().width, 0.f);
    EXPECT_TRUE(box.press(centerOf(box.confirmRect())));
    bul::MessageBoxAction action{};
    ASSERT_TRUE(box.takeAction(action));
    EXPECT_EQ(action, bul::MessageBoxAction::Confirm);
    EXPECT_FALSE(box.takeAction(action));
}

TEST(MessageBox, CancelButtonRequestsCancel) {
    bul::test::FakeCanvas  canvas;
    bul::Theme const       theme = testTheme();
    bul::MessageBoxOptions options;
    options.message          = "Go?";
    options.showCancelButton = true;

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    ASSERT_GT(box.cancelRect().width, 0.f);
    EXPECT_TRUE(box.press(centerOf(box.cancelRect())));
    bul::MessageBoxAction action{};
    ASSERT_TRUE(box.takeAction(action));
    EXPECT_EQ(action, bul::MessageBoxAction::Cancel);
}

TEST(MessageBox, DismissReportsCancelUnlessDistinguished) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto pressClose = [&](bul::MessageBoxOptions options, bool distinguish) {
        options.showCancelButton        = true;
        options.distinguishCancelAndClose = distinguish;
        options.message                 = "Go?";
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.press(centerOf(box.closeRect())));
        bul::MessageBoxAction action{};
        bool const            taken = box.takeAction(action);
        return taken ? action : bul::MessageBoxAction::Confirm;
    };
    EXPECT_EQ(pressClose({}, false), bul::MessageBoxAction::Cancel);
    EXPECT_EQ(pressClose({}, true), bul::MessageBoxAction::Close);

    // Clicking the mask: Cancel while merging, nothing when clicks are disabled.
    {
        bul::MessageBoxOptions options;
        options.message          = "Go?";
        options.showCancelButton = true;
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.press({2.f, 2.f}));
        bul::MessageBoxAction action{};
        ASSERT_TRUE(box.takeAction(action));
        EXPECT_EQ(action, bul::MessageBoxAction::Cancel);
    }
    {
        bul::MessageBoxOptions options;
        options.message          = "Go?";
        options.showCancelButton = true;
        options.closeOnClickModal = false;
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.press({2.f, 2.f}));
        bul::MessageBoxAction action{};
        EXPECT_FALSE(box.takeAction(action));
    }
    // No cancel button: a dismiss is Close.
    {
        bul::MessageBoxOptions options;
        options.message = "Go?";
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.press(centerOf(box.closeRect())));
        bul::MessageBoxAction action{};
        ASSERT_TRUE(box.takeAction(action));
        EXPECT_EQ(action, bul::MessageBoxAction::Close);
    }
}

TEST(MessageBox, EscapeRespectsCloseOnPressEscape) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    auto pressEscape = [&](bul::MessageBoxOptions options) {
        options.message          = "Go?";
        options.showCancelButton = true;
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.key({bul::Key::Escape, false, false}));
        bul::MessageBoxAction action{};
        bool const            taken = box.takeAction(action);
        return taken ? action : bul::MessageBoxAction::Confirm;
    };
    EXPECT_EQ(pressEscape({}), bul::MessageBoxAction::Cancel);
    {
        bul::MessageBoxOptions options;
        options.distinguishCancelAndClose = true;
        EXPECT_EQ(pressEscape(options), bul::MessageBoxAction::Close);
    }
    {
        bul::MessageBoxOptions options;
        options.message            = "Go?";
        options.showCancelButton   = true;
        options.closeOnPressEscape = false;
        bul::MessageBox box{options};
        box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
        EXPECT_TRUE(box.key({bul::Key::Escape, false, false}));
        bul::MessageBoxAction action{};
        EXPECT_FALSE(box.takeAction(action));
    }
}

TEST(MessageBox, PromptInputValidationBlocksConfirm) {
    bul::test::FakeCanvas  canvas;
    bul::Theme const       theme = testTheme();
    bul::MessageBoxOptions options;
    options.title            = "Email";
    options.message          = "Enter the email";
    options.showInput        = true;
    options.inputValue       = "a";
    options.inputValidator   = [](std::string const& value) { return value == "ok@example.com"; };
    options.inputErrorMessage = "Invalid email";

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    ASSERT_GT(box.inputRect().width, 0.f);
    EXPECT_FALSE(box.inputInvalid());

    // Clicking into the field starts live validation: "a" is not valid.
    EXPECT_TRUE(box.press(centerOf(box.inputRect())));
    EXPECT_TRUE(box.acceptsTextInput());
    EXPECT_TRUE(box.inputInvalid());
    {
        bul::test::FakeCanvas painted;
        box.paint(painted, theme);
        EXPECT_TRUE(hasText(painted, "Invalid email"));
    }
    bul::MessageBoxAction action{};
    EXPECT_TRUE(box.press(centerOf(box.confirmRect())));
    EXPECT_FALSE(box.takeAction(action)); // Confirm is blocked while invalid

    // Replace the text: Backspace removes "a", typing the valid email validates.
    EXPECT_TRUE(box.key({bul::Key::Backspace, false, false}));
    EXPECT_EQ(box.inputValue(), "");
    box.textInput("ok@example.com");
    EXPECT_EQ(box.inputValue(), "ok@example.com");
    EXPECT_FALSE(box.inputInvalid());
    EXPECT_TRUE(box.key({bul::Key::Enter, false, false}));
    ASSERT_TRUE(box.takeAction(action));
    EXPECT_EQ(action, bul::MessageBoxAction::Confirm);
}

TEST(MessageBox, WrapsLongMessagesToTheDialogWidth) {
    bul::test::FakeCanvas  canvas;
    bul::Theme const       theme = testTheme();
    bul::MessageBoxOptions options;
    options.message = "This is a long message that needs more than one line inside the dialog box";

    bul::MessageBox box{options};
    box.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    box.paint(canvas, theme);

    int messageLines = 0;
    for (auto const& entry : canvas.texts) {
        if (entry.value == "OK") {
            continue;
        }
        ++messageLines;
        EXPECT_LE(canvas.textWidth(entry.value, entry.size), box.dialogRect().width - 2.f * 18.f + 0.01f);
    }
    EXPECT_GE(messageLines, 2);
}

TEST(MessageBox, CenterOptionCentresTheTitle) {
    bul::test::FakeCanvas canvas;
    bul::Theme const      theme = testTheme();

    bul::MessageBoxOptions leftOptions;
    leftOptions.title   = "Hi";
    leftOptions.message = "Hello";
    bul::MessageBox left{leftOptions};
    left.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    bul::test::FakeCanvas leftCanvas;
    left.paint(leftCanvas, theme);

    bul::MessageBoxOptions centerOptions = leftOptions;
    centerOptions.center                 = true;
    bul::MessageBox centered{centerOptions};
    centered.layout({0.f, 0.f, 640.f, 360.f}, theme, canvas);
    bul::test::FakeCanvas centerCanvas;
    centered.paint(centerCanvas, theme);

    auto const* leftTitle   = findText(leftCanvas, "Hi");
    auto const* centerTitle = findText(centerCanvas, "Hi");
    ASSERT_NE(leftTitle, nullptr);
    ASSERT_NE(centerTitle, nullptr);
    EXPECT_GT(centerTitle->topLeft.x, leftTitle->topLeft.x);
}

TEST(MessageBox, KeepsCallbacksAndInputValueFromTheOptions) {
    bul::MessageBoxOptions options;
    options.showInput    = true;
    options.inputValue   = "draft";
    options.callback     = [](bul::MessageBoxAction, std::string const&) {};
    options.beforeClose  = [](bul::MessageBoxAction, std::string const&) { return true; };

    bul::MessageBox box{options};
    EXPECT_EQ(box.inputValue(), "draft");
    EXPECT_TRUE(box.options().callback);
    EXPECT_TRUE(box.options().beforeClose);

    bul::MessageBoxOptions plain;
    plain.inputValue     = "ignored";
    bul::MessageBox plainBox{plain};
    EXPECT_EQ(plainBox.inputValue(), "");
}
