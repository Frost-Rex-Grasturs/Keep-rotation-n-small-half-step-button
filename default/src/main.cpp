#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GJRotationControl.hpp>

using namespace geode::prelude;

static float s_baseRotation = 0.0f;

class StepOffsetObj : public CCObject {
public:
    CCPoint m_offset;
    static StepOffsetObj* create(CCPoint offset) {
        auto ret = new StepOffsetObj();
        ret->m_offset = offset;
        ret->autorelease();
        return ret;
    }
};

class $modify(KeepRotControl, GJRotationControl) {
    struct Fields {
        CCLabelBMFont* m_angleLabel = nullptr;
    };

    bool init() {
        if (!GJRotationControl::init()) return false;

        auto label = CCLabelBMFont::create("0.0 deg", "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({0.f, 48.f});
        label->setID("rotation-angle-label"_spr);
        this->addChild(label);
        m_fields->m_angleLabel = label;

        return true;
    }

    void setAngle(float angle) {
        GJRotationControl::setAngle(angle);
        if (m_fields->m_angleLabel) {
            float totalAngle = std::fmod(s_baseRotation + angle, 360.0f);
            if (totalAngle < 0.0f) totalAngle += 360.0f;
            m_fields->m_angleLabel->setString(fmt::format("{:.1f} deg", totalAngle).c_str());
        }
    }
};

class $modify(KeepRotEditorUI, EditorUI) {
    void updateRotationDisplay() {
        float rot = 0.0f;
        if (m_selectedObject) {
            rot = m_selectedObject->getRotation();
        } else if (m_selectedObjects && m_selectedObjects->count() > 0) {
            if (auto firstObj = static_cast<GameObject*>(m_selectedObjects->objectAtIndex(0))) {
                rot = firstObj->getRotation();
            }
        }

        s_baseRotation = std::fmod(rot, 360.0f);
        if (s_baseRotation < 0.0f) s_baseRotation += 360.0f;

        if (m_rotationControl) {
            m_rotationControl->setAngle(0.0f);
        }
    }

    void selectObject(GameObject* obj, bool filter) {
        EditorUI::selectObject(obj, filter);
        updateRotationDisplay();
    }

    void selectObjects(CCArray* objs, bool filter) {
        EditorUI::selectObjects(objs, filter);
        updateRotationDisplay();
    }

    void createMoveMenu() {
        EditorUI::createMoveMenu();

        auto createStepBtn = [&](const char* text, CCPoint offset, const char* id) {
            auto spr = ButtonSprite::create(text, 24, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.45f);
            spr->setScale(0.65f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(KeepRotEditorUI::onCustomMoveStep)
            );
            btn->setID(id);
            btn->setUserObject("step-offset"_spr, StepOffsetObj::create(offset));
            return btn;
        };

        // Add Small Step (1 unit) and Half Step (15 units) move buttons
        if (auto menu = this->getChildByID("move-buttons-menu")) {
            menu->addChild(createStepBtn("S-Up", {0.f, 1.f}, "small-step-up"_spr));
            menu->addChild(createStepBtn("S-Dn", {0.f, -1.f}, "small-step-down"_spr));
            menu->addChild(createStepBtn("S-Lt", {-1.f, 0.f}, "small-step-left"_spr));
            menu->addChild(createStepBtn("S-Rt", {1.f, 0.f}, "small-step-right"_spr));

            menu->addChild(createStepBtn("H-Up", {0.f, 15.f}, "half-step-up"_spr));
            menu->addChild(createStepBtn("H-Dn", {0.f, -15.f}, "half-step-down"_spr));
            menu->addChild(createStepBtn("H-Lt", {-15.f, 0.f}, "half-step-left"_spr));
            menu->addChild(createStepBtn("H-Rt", {15.f, 0.f}, "half-step-right"_spr));
            menu->updateLayout();
        }
    }

    void onCustomMoveStep(CCObject* sender) {
        if (auto node = static_cast<CCNode*>(sender)) {
            if (auto val = static_cast<StepOffsetObj*>(node->getUserObject("step-offset"_spr))) {
                if (m_selectedObject) {
                    this->moveObject(m_selectedObject, val->m_offset);
                } else if (m_selectedObjects) {
                    for (auto obj : CCArrayExt<GameObject*>(m_selectedObjects)) {
                        this->moveObject(obj, val->m_offset);
                    }
                }
            }
        }
    }
};
