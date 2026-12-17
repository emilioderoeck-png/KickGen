#pragma once
// The kick browser: genres on the left, the kicks of the selected genre on the right.
// Click a kick to load it (and hear it, when "Play on select" is on). Right-click one of your own kicks to delete it.

#include "../PluginProcessor.h"
#include "KickLookAndFeel.h"

namespace kgui
{

class LibraryPanel : public juce::Component
{
public:
    std::function<void()> onKickLoaded;

    explicit LibraryPanel(KickGenProcessor& p) : proc(p)
    {
        genres.setModel(&genreModel);
        kicks.setModel(&kickModel);
        genres.setRowHeight(26);
        kicks.setRowHeight(26);
        addAndMakeVisible(genres);
        addAndMakeVisible(kicks);
        playOnSelect.setButtonText("Play on select");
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
        g.setColour(Colours::panel);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
        g.setColour(Colours::accent);
        g.fillRoundedRectangle(12.0f, 12.0f, 3.0f, 12.0f, 1.5f);
        g.setColour(Colours::text);
        g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        g.drawText("LIBRARY", 22, 8, 200, 20, juce::Justification::centredLeft);
        g.setColour(Colours::outline);
        g.drawVerticalLine(genres.getRight() + 3, (float) genres.getY(), (float) genres.getBottom());
        if (kickRows.empty())
        {
            g.setColour(Colours::textDim);
            g.setFont(juce::Font(juce::FontOptions(12.0f)));
            g.drawFittedText("No saved kicks yet.\nUse SAVE to keep a kick here.", kicks.getBounds().reduced(8), juce::Justification::centredTop, 3);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(8);
        r.removeFromTop(26);
        playOnSelect.setBounds(r.removeFromBottom(26).reduced(4, 0));
        r.removeFromBottom(4);
        genres.setBounds(r.removeFromLeft(r.getWidth() * 46 / 100));
        r.removeFromLeft(7);
        kicks.setBounds(r);
    }

    void selectCurrentKick()
    {
        const int idx = proc.currentEntry();
        for (size_t i = 0; i < kickRows.size(); ++i)
            if (kickRows[i] == idx) { kicks.selectRow((int) i, false, true); return; }
        kicks.deselectAllRows();
    }

private:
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
        if (playOnSelect.getToggleState()) proc.audition();
        if (onKickLoaded) onKickLoaded();
    }

    static void paintRow(juce::Graphics& g, const juce::String& text, int w, int h, bool selected, juce::Colour accent)
    {
        if (selected)
        {
            g.setColour(accent.withAlpha(0.18f));
            g.fillRoundedRectangle(2.0f, 1.0f, (float) w - 4.0f, (float) h - 2.0f, 5.0f);
            g.setColour(accent);
            g.fillRoundedRectangle(2.0f, 6.0f, 3.0f, (float) h - 12.0f, 1.5f);
        }
        g.setColour(selected ? Colours::text : Colours::text.withAlpha(0.8f));
        g.setFont(juce::Font(juce::FontOptions(13.0f)));
        g.drawText(text, 12, 0, w - 16, h, juce::Justification::centredLeft, true);
    }

    struct GenreModel : juce::ListBoxModel
    {
        explicit GenreModel(LibraryPanel& o) : owner(o) {}
        int getNumRows() override { return owner.genreList.size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            paintRow(g, owner.genreList[row], w, h, sel, Colours::accent);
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
            paintRow(g, e.name, w - 36, h, sel, Colours::accent);
            g.setColour(Colours::textDim);
            g.setFont(juce::Font(juce::FontOptions(11.0f)));
            g.drawText(kg::noteName(e.settings.i(kg::pNote)), w - 40, 0, 34, h, juce::Justification::centredRight);
        }
        void listBoxItemClicked(int row, const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
            {
                if (row < 0 || row >= (int) owner.kickRows.size()) return;
                const int idx = owner.kickRows[(size_t) row];
                if (! owner.proc.library()[(size_t) idx].user) return;
                juce::PopupMenu m;
                m.addItem(1, "Delete \"" + owner.proc.library()[(size_t) idx].name + "\"");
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
    int selectedGenre = 0;
    GenreModel genreModel { *this };
    KickModel kickModel { *this };
    juce::ListBox genres, kicks;
    juce::ToggleButton playOnSelect;
};

} // namespace kgui
