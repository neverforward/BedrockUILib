#include "gtest/gtest.h"

#include <memory>
#include <vector>

#include "bul/Widget.h"

namespace {

/// A custom container that exposes its current page through children() but
/// never sets parent links.
class ChildrenOnly final : public bul::Widget {
public:
    void adopt(std::unique_ptr<bul::Widget> child) {
        mChild = std::move(child);
        mChildPtr = mChild.get();
    }

    [[nodiscard]] std::vector<bul::Widget*> children() const override {
        if (mChildPtr != nullptr) {
            return {mChildPtr};
        }
        return {};
    }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override { return {}; }
    void               paintContent(bul::Canvas&, bul::Theme const&) const override {}

private:
    std::unique_ptr<bul::Widget> mChild;
    bul::Widget*                 mChildPtr{};
};

/// A custom container that sets parent links but does not override children().
class ParentOnly final : public bul::Widget {
public:
    void adopt(std::unique_ptr<bul::Widget> child) {
        child->setParent(this);
        mChild = std::move(child);
    }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override { return {}; }
    void               paintContent(bul::Canvas&, bul::Theme const&) const override {}

private:
    std::unique_ptr<bul::Widget> mChild;
};

} // namespace

TEST(WidgetTree, FindsDescendantsThroughParentLinks) {
    bul::Stack root{bul::Stack::Direction::Vertical};
    auto       child    = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
    auto       grand    = std::make_unique<bul::Label>("deep");
    bul::Widget* const grandPtr = grand.get();
    child->add(std::move(grand));
    bul::Widget* const childPtr = child.get();
    root.add(std::move(child));

    EXPECT_TRUE(bul::containsWidget(root, &root));
    EXPECT_TRUE(bul::containsWidget(root, childPtr));
    EXPECT_TRUE(bul::containsWidget(root, grandPtr));
    EXPECT_FALSE(bul::containsWidget(root, nullptr));
}

TEST(WidgetTree, DetachedWidgetIsNotFound) {
    bul::Stack root{bul::Stack::Direction::Vertical};
    auto       label = std::make_unique<bul::Label>("lonely");

    EXPECT_FALSE(bul::containsWidget(root, label.get()));

    // A widget with a parent that leads elsewhere is not part of this root.
    bul::Stack other{bul::Stack::Direction::Vertical};
    other.add(std::move(label));
    EXPECT_FALSE(bul::containsWidget(root, other.children()[0]));
    EXPECT_TRUE(bul::containsWidget(other, other.children()[0]));
}

TEST(WidgetTree, ChildrenViewCountsWithoutParentLinks) {
    ChildrenOnly root;
    auto         label = std::make_unique<bul::Label>("page");
    bul::Widget* const labelPtr = label.get();
    root.adopt(std::move(label));

    EXPECT_TRUE(bul::containsWidget(root, labelPtr));
}

TEST(WidgetTree, ParentLinksCountWithoutChildrenView) {
    ParentOnly root;
    auto       label = std::make_unique<bul::Label>("page");
    bul::Widget* const labelPtr = label.get();
    root.adopt(std::move(label));

    EXPECT_TRUE(bul::containsWidget(root, labelPtr));
}
