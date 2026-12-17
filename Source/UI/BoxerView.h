#pragma once
// A little boxer at the bottom of the spine who throws a jab at a heavy bag on every kick, so he punches on the beat
// while Logic plays. Between hits he bounces on his toes and the bag swings out its last punch.

#include <juce_gui_basics/juce_gui_basics.h>
#include "KickLookAndFeel.h"

namespace kgui
{

class BoxerView : public juce::Component
{
public:
    BoxerView() { setInterceptsMouseClicks(false, false); }

    // a kick: throw the jab, the bag gets hit when the glove lands
    void punch()
    {
        punchT = 0.0f;
        bagHitPending = true;
    }

    // called by the editor's timer, dt in seconds
    void tick(float dt)
    {
        bob += dt * 7.0f;
        if (punchT >= 0.0f)
        {
            punchT += dt / punchTime;
            if (bagHitPending && punchT >= 0.38f) { bagVel += 5.5f; bagHitPending = false; }
            if (punchT >= 1.0f) punchT = -1.0f;
        }
        // damped pendulum
        const float acc = -38.0f * bagAngle - 3.2f * bagVel;
        bagVel += acc * dt;
        bagAngle += bagVel * dt;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float floorY = h - 10.0f;

        // floor line
        g.setColour(Colours::bone.withAlpha(0.35f));
        g.fillRect(4.0f, floorY, w - 8.0f, 2.0f);

        // the bag: a chain from the top, a red bag with a bone band, swinging about the hook
        const juce::Point<float> hook(w - 24.0f, 6.0f);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.addTransform(juce::AffineTransform::rotation(-bagAngle * 0.35f, hook.x, hook.y));
            g.setColour(Colours::dim);
            for (float y = hook.y; y < hook.y + 46.0f; y += 7.0f) g.drawEllipse(hook.x - 2.5f, y, 5.0f, 7.0f, 1.6f);
            auto bag = juce::Rectangle<float>(hook.x - 13.0f, hook.y + 50.0f, 26.0f, 78.0f);
            g.setColour(Colours::red);
            g.fillRoundedRectangle(bag, 9.0f);
            g.setColour(Colours::bone);
            g.fillRect(bag.getX(), bag.getY() + 12.0f, bag.getWidth(), 6.0f);
            g.fillRect(bag.getX(), bag.getBottom() - 18.0f, bag.getWidth(), 6.0f);
            g.setColour(Colours::bone);
            g.drawRoundedRectangle(bag, 9.0f, 2.0f);
        }

        // the boxer, facing right, bouncing on his toes
        const float p = punchT < 0.0f ? 0.0f : std::sin(juce::MathConstants<float>::pi * juce::jmin(1.0f, punchT));   // 0 -> 1 -> 0
        const float hop = std::abs(std::sin(bob)) * 3.0f * (1.0f - p);
        const float x0 = 8.0f + p * 6.0f;                 // leans into the punch
        const float baseY = floorY - hop;
        auto P = [&](float x, float y) { return juce::Point<float>(x0 + x, baseY - y); };

        const auto skin = Colours::bone, kit = Colours::red;
        const juce::PathStrokeType limb(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        auto line = [&](juce::Point<float> a, juce::Point<float> b, juce::Point<float> c, juce::Colour col)
        {
            juce::Path l;
            l.startNewSubPath(a);
            l.quadraticTo(b, c);
            g.setColour(col);
            g.strokePath(l, limb);
        };

        // legs and boots
        line(P(16, 44), P(10, 24), P(8, 4), skin);
        line(P(22, 44), P(30, 24), P(32, 4), skin);
        g.setColour(kit);
        g.fillRect(P(2, 6).x, P(2, 6).y, 11.0f, 7.0f);
        g.fillRect(P(28, 6).x, P(28, 6).y, 11.0f, 7.0f);

        // back arm (the guard): shoulder to a glove by the chin
        line(P(18, 74), P(30, 66), P(34, 80), skin);
        g.setColour(kit);
        g.fillEllipse(P(29, 88).x, P(29, 88).y, 12.0f, 12.0f);

        // torso and shorts
        g.setColour(skin);
        g.fillRoundedRectangle(P(9, 80).x, P(9, 80).y, 20.0f, 34.0f, 6.0f);
        g.setColour(kit);
        g.fillRect(P(8, 52).x, P(8, 52).y, 22.0f, 12.0f);
        g.setColour(Colours::bone);
        g.fillRect(P(8, 52).x, P(8, 52).y, 22.0f, 2.5f);

        // head with a red headband
        const auto head = P(19, 96);
        g.setColour(skin);
        g.fillEllipse(head.x - 9.0f, head.y - 9.0f, 18.0f, 18.0f);
        g.setColour(kit);
        g.fillRect(head.x - 9.0f, head.y - 6.0f, 18.0f, 4.0f);
        g.fillRect(head.x - 14.0f, head.y - 5.0f + std::sin(bob * 1.3f) * 1.5f, 6.0f, 3.0f);   // headband tail
        g.setColour(Colours::ink);
        g.fillRect(head.x + 4.0f, head.y, 2.5f, 2.5f);

        // lead arm: from the guard out to the bag and back
        const auto shoulder = P(24, 76);
        const auto glove = P(34.0f + p * (w - 86.0f), 82.0f - p * 4.0f);
        const auto elbow = P(30.0f + p * (w - 86.0f) * 0.5f, 68.0f + p * 4.0f);
        line(shoulder, elbow, glove, skin);
        g.setColour(kit);
        g.fillEllipse(glove.x - 7.0f, glove.y - 7.0f, 15.0f, 14.0f);
        g.setColour(Colours::bone);
        g.drawEllipse(glove.x - 7.0f, glove.y - 7.0f, 15.0f, 14.0f, 1.5f);

        // impact lines when the jab lands
        if (punchT > 0.34f && punchT < 0.62f)
        {
            g.setColour(Colours::bone);
            const float gx = glove.x + 9.0f, gy = glove.y;
            g.drawLine(gx - 2.0f, gy - 12.0f, gx + 1.0f, gy - 20.0f, 2.0f);
            g.drawLine(gx - 8.0f, gy - 10.0f, gx - 10.0f, gy - 18.0f, 2.0f);
            g.drawLine(gx - 2.0f, gy + 12.0f, gx + 1.0f, gy + 20.0f, 2.0f);
        }
    }

private:
    static constexpr float punchTime = 0.22f;
    float punchT = -1.0f, bob = 0.0f, bagAngle = 0.0f, bagVel = 0.0f;
    bool bagHitPending = false;
};

} // namespace kgui
