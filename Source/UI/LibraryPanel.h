#pragma once
// The fight card: divisions (genres, plus your own kicks) on top, the kicks of the chosen division below.
// Click a kick to load it (and hear it, when "Play on select" is on). Right-click one of your own kicks to delete it.

#include "../PluginProcessor.h"
#include "KickLookAndFeel.h"

namespace kgui
{

class LibraryPanel : public juce::Component
{
public:
    std::function<void()> onKickLoaded;
    std::function<void()> onAudition;   // plays the kick (the editor adds the hit effects)

    explicit LibraryPanel(KickGenProcessor& p) : proc(p)
    {
        genres.setModel(&genreModel);
        kicks.setModel(&kickModel);
        genres.setRowHeight(genreRowH);
        kicks.setRowHeight(kickRowH);
        for (auto* l : { &genres, &kicks })
        {
            l->setOutlineThickness(0);
            l->getViewport()->setScrollBarThickness(8);
            addAndMakeVisible(l);
        }
        playOnSelect.setButtonText("PLAY ON SELECT");
        playOnSelect.getProperties().set("checkbox", true);
        playOnSelect.setColour(juce::ToggleButton::textColourId, Colours::ink);
        playOnSelect.setToggleState(true, juce::dontSendNotification);
        addAndMakeVisible(playOnSelect);
        refresh();
    }

    void refresh()
    {
        genreList.clear();
        for (auto& g : kg::genreNames()) genreList.add(g);
        genreList.add("My Kicks");
        genres.updateContent();
        // follow the loaded kick's genre
        const auto cur = proc.kickGenre();
        const int gi = genreList.indexOf(cur);
        if (gi >= 0) selectedGenre = gi;
        genres.selectRow(selectedGenre, false, true);
        rebuildKicks();
    }

    void paint(juce::Graphics& g) override
    {
        auto head = roughTextPath("FIGHT CARD", Fonts::anton(50.0f), { 0.0f, -4.0f, (float) getWidth(), 56.0f },
                                  juce::Justification::centredLeft, 1.0f, 11);
        fillWorn(g, head, Colours::ink, Colours::red, 0.01f, 5);
        juce::Path rule;
        rule.addRectangle(0.0f, 56.0f, (float) getWidth(), 7.0f);
        g.setColour(Colours::ink);
        g.fillPath(rule, juce::AffineTransform::rotation(-0.012f, 0.0f, 56.0f));

        g.fillRect(0, cardTop - 44, getWidth(), 7);
        g.setFont(Fonts::anton(23.0f));
        g.drawText(genreList[selectedGenre] == "My Kicks" ? "YOUR CORNER" : "ON THE CARD", 0, cardTop - 36, getWidth(), 30,
                   juce::Justification::centredLeft);
        if (kickRows.empty())
        {
            g.setFont(Fonts::type(14.0f));
            g.drawFittedText("No saved kicks yet.\nHit SAVE to put one in your corner.", kicks.getBounds().reduced(4), juce::Justification::topLeft, 3);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop(72);
        playOnSelect.setBounds(r.removeFromBottom(26));
        r.removeFromBottom(8);
        genres.setBounds(r.removeFromTop(genreRowH * genreList.size()));
        r.removeFromTop(50);
        cardTop = r.getY();
        kicks.setBounds(r);
    }

    void selectCurrentKick()
    {
        const int idx = proc.currentEntry();
        for (size_t i = 0; i < kickRows.size(); ++i)
            if (kickRows[i] == idx) { kicks.selectRow((int) i, false, true); kicks.repaint(); return; }
        kicks.deselectAllRows();
    }

private:
    static constexpr int genreRowH = 24, kickRowH = 34;

    void rebuildKicks()
    {
        kickRows.clear();
        const auto& lib = proc.library();
        const auto g = genreList[selectedGenre];
        for (size_t i = 0; i < lib.size(); ++i) if (lib[i].genre == g) kickRows.push_back((int) i);
        kicks.updateContent();
        selectCurrentKick();
        repaint();
    }

    void loadRow(int row)
    {
        if (row < 0 || row >= (int) kickRows.size()) return;
        proc.loadEntry(kickRows[(size_t) row]);
        if (playOnSelect.getToggleState()) { if (onAudition) onAudition(); else proc.audition(); }
        if (onKickLoaded) onKickLoaded();
    }

    struct GenreModel : juce::ListBoxModel
    {
        explicit GenreModel(LibraryPanel& o) : owner(o) {}
        int getNumRows() override { return owner.genreList.size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            const bool mine = owner.genreList[row] == "My Kicks";
            const auto text = mine ? juce::String("YOUR CORNER (MY KICKS)") : owner.genreList[row].toUpperCase();
            if (sel)
            {
                // the chosen division: an ink slab, tilted, in red
                const auto f = Fonts::anton(20.0f);
                const float tw = juce::GlyphArrangement::getStringWidth(f, text) + 20.0f;
                auto slab = juce::Rectangle<float>(1.0f, 1.0f, juce::jmin(tw, (float) w - 6.0f), (float) h - 2.0f);
                juce::Graphics::ScopedSaveState s(g);
                g.addTransform(juce::AffineTransform::rotation(-0.035f, slab.getCentreX(), slab.getCentreY()));
                g.setColour(Colours::ink);
                g.fillRect(slab);
                g.setColour(Colours::red);
                g.setFont(f);
                g.drawText(text, slab.reduced(10.0f, 0.0f), juce::Justification::centredLeft);
                return;
            }
            g.setColour(Colours::ink);
            g.setFont(Fonts::anton(17.0f).withExtraKerningFactor(0.03f));
            g.drawText(text, 0, 0, w, h, juce::Justification::centredLeft);
            if (mine) g.fillRect(0, h - 4, (int) juce::GlyphArrangement::getStringWidth(Fonts::anton(17.0f).withExtraKerningFactor(0.03f), text), 3);
        }
        void selectedRowsChanged(int row) override
        {
            if (row < 0) return;
            owner.selectedGenre = row;
            owner.rebuildKicks();
        }
        LibraryPanel& owner;
    };

    struct KickModel : juce::ListBoxModel
    {
        explicit KickModel(LibraryPanel& o) : owner(o) {}
        int getNumRows() override { return (int) owner.kickRows.size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            if (row < 0 || row >= (int) owner.kickRows.size()) return;
            const auto& e = owner.proc.library()[(size_t) owner.kickRows[(size_t) row]];
            // the chosen fighter sticks out of the line-up in bone with a hard shadow
            auto r = juce::Rectangle<float>(sel ? 0.0f : 10.0f, 2.0f, (float) w - (sel ? 14.0f : 14.0f), (float) h - 6.0f);
            juce::Graphics::ScopedSaveState s(g);
            if (sel)
            {
                g.addTransform(juce::AffineTransform::rotation(0.018f, r.getCentreX(), r.getCentreY()));
                g.setColour(Colours::ink);
                g.fillRect(r.translated(5.0f, 3.0f));
            }
            g.setColour(sel ? Colours::bone : Colours::ink);
            g.fillRect(r);
            auto t = r.reduced(8.0f, 0.0f);
            g.setColour(Colours::red);
            g.setFont(Fonts::anton(17.0f));
            g.drawText(juce::String(row + 1), t.removeFromLeft(22.0f), juce::Justification::centredLeft);
            const auto fg = sel ? Colours::ink : Colours::bone;
            g.setColour(fg);
            g.drawText(kg::noteName(e.settings.i(kg::pNote)), t.removeFromRight(34.0f), juce::Justification::centredRight);
            g.setFont(Fonts::type(15.0f));
            g.drawFittedText(e.name, t.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        }
        void listBoxItemClicked(int row, const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
            {
                if (row < 0 || row >= (int) owner.kickRows.size()) return;
                const int idx = owner.kickRows[(size_t) row];
                if (! owner.proc.library()[(size_t) idx].user) return;
                juce::PopupMenu m;
                m.addItem(1, "DELETE \"" + owner.proc.library()[(size_t) idx].name.toUpperCase() + "\"");
                juce::Component::SafePointer<LibraryPanel> safe(&owner);
                m.showMenuAsync(juce::PopupMenu::Options(), [safe, idx](int r)
                {
                    if (r == 1 && safe != nullptr) { safe->proc.deleteUserKick(idx); safe->rebuildKicks(); }
                });
                return;
            }
            owner.loadRow(row);
        }
        void returnKeyPressed(int row) override { owner.loadRow(row); }
        LibraryPanel& owner;
    };

    KickGenProcessor& proc;
    juce::StringArray genreList;
    std::vector<int> kickRows;
    int selectedGenre = 0, cardTop = 500;
    GenreModel genreModel { *this };
    KickModel kickModel { *this };
    juce::ListBox genres, kicks;
    juce::ToggleButton playOnSelect;
};

} // namespace kgui
