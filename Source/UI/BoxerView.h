#pragma once
// The fighter at the bottom of the spine. He punches a heavy bag on every kick, swapping hands, and the first beat
// of each bar is a power shot. When a glove lands, time almost stops for a moment (hit-stop): the panel cuts to a
// flat-colour impact frame, the bag folds in around the glove, then everything snaps back.
//
// All drawing is in panel units (104 x 300), which is the component's own size inside the editor.

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <vector>
#include "KickLookAndFeel.h"

namespace kgui
{

class BoxerView : public juce::Component
{
public:
    using Pt = juce::Point<float>;

    BoxerView() { setInterceptsMouseClicks(false, false); }

    // a kick. power: 1 = first beat of a bar, 0 = not, -1 = unknown (no host transport): every 4th hit of a run
    void punch(int power, float hostBpm)
    {
        if (hostBpm > 20.0f) beatLen = 60.0f / hostBpm;
        else if (rt - lastHit > 0.15f && rt - lastHit < 1.6f) beatLen = juce::jlimit(0.25f, 1.5f, lerp(beatLen, rt - lastHit, 0.5f));

        const bool fresh = rt - prevHit > 1.6f;
        const bool pw = power >= 0 ? power == 1 : (fresh || barCount == 3);
        barCount = pw ? 0 : barCount + 1;

        side = pw ? 1 : 1 - side;
        Hit h { t, side, pw, false, true };
        hit = h;
        (side ? hitR : hitF) = h;
        lastHit = rt;
        combo = (fresh ? 0 : combo) + 1;
        prevHit = rt;
        comboPop = 1.0f;
        comboAlpha = 1.0f;
    }

    // called by the editor's timer, dt in real seconds
    void tick(float dt)
    {
        rt += dt;
        float scale = 1.0f;
        if (rt < stopEnd) scale = 0.035f;
        else if (rt < stopEnd + 0.14f) scale = lerp(0.2f, 1.0f, easeOut((rt - stopEnd) / 0.14f));
        const float adt = dt * scale;
        t += adt;

        const bool playing = rt - lastHit < juce::jmax(1.0f, 2.2f * beatLen);
        if (playing)
        {
            idle = juce::jmax(0.0f, idle - dt * 2.0f);
            const float next = lastHit + beatLen;
            hasPred = next > rt;
            pred = t + (next - rt);
            nextPower = barCount == 3;
            nextSide = nextPower ? 1 : 1 - side;
        }
        else
        {
            hasPred = false;
            idle = juce::jmin(1.0f, idle + dt * 1.2f);
        }

        if (hit.valid && ! hit.landed && t - hit.time >= outTime(hit))
        {
            hit.landed = true;
            (hit.side ? hitR : hitF).landed = true;
            const auto p = pose(t);
            bag.hy = hit.side ? p.rG.y - 0.5f : p.fG.y;
            bag.D = hit.power ? 11.0f : 7.5f;
            bag.DV = hit.power ? 160.0f : 90.0f;
            bag.BV += hit.power ? 150.0f : 85.0f;
            bag.angV += hit.power ? 0.2f : 0.08f;
            land = { rt, hit.power, bagLeft(bag, bag.hy), bag.hy, true };
            stopEnd = rt + (hit.power ? 0.15f : 0.065f);
            auto& r = random;
            for (int i = 0; i < (hit.power ? 6 : 2); ++i)
                drops.push_back({ p.head.x - 8.0f + r.nextFloat() * 4.0f, p.head.y - 2.0f + r.nextFloat() * 6.0f,
                                  -20.0f - r.nextFloat() * 40.0f, -40.0f - r.nextFloat() * 50.0f, 0.7f });
        }

        bag.DV += (-650.0f * bag.D - 17.0f * bag.DV) * adt;  bag.D += bag.DV * adt;  if (bag.D < 0.0f) bag.D *= 0.5f;
        bag.BV += (-190.0f * bag.B - 6.0f * bag.BV) * adt;   bag.B += bag.BV * adt;
        bag.angV += (-24.0f * bag.ang - 1.3f * bag.angV) * adt; bag.ang += bag.angV * adt;

        comboPop = juce::jmax(0.0f, comboPop - dt * 5.0f);
        if (rt - lastHit > 1.6f) comboAlpha = juce::jmax(0.0f, comboAlpha - dt * 2.5f);
        for (auto& d : drops) { d.life -= dt; d.vy += 260.0f * dt; d.x += d.vx * dt; d.y += d.vy * dt; }
        drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop& d) { return d.life <= 0.0f; }), drops.end());
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.addTransform(juce::AffineTransform::scale((float) getWidth() / W, (float) getHeight() / H));
        render(g);
    }

private:
    // ---------------------------------------------------------------- data
    static constexpr float W = 104.0f, H = 300.0f, FLOOR = 288.0f;
    struct Hit { float time = 0; int side = 0; bool power = false, landed = false, valid = false; };
    struct Land { float rt = 0; bool power = false; float x = 70, y = 190; bool valid = false; };
    struct Bag { float ang = 0, angV = 0, D = 0, DV = 0, B = 0, BV = 0, hy = 190; };
    struct Drop { float x, y, vx, vy, life; };
    struct Pose { float eF, eR; bool pR; float ant, calm; Pt hip, sh, head, fS, rS, fG, rG, fE, rE, fAnk, rAnk, fHip, rHip, fK, rK; };

    float rt = 0, t = 0, stopEnd = -9, pred = 0, beatLen = 0.5f, idle = 1;
    bool hasPred = false, nextPower = true;
    int nextSide = 1, side = 0, barCount = 0, combo = 0;
    float comboPop = 0, comboAlpha = 0, prevHit = -9, lastHit = -9;
    Hit hit, hitF, hitR;
    Land land;
    Bag bag;
    std::vector<Drop> drops;
    juce::Random random { 7 };
    bool impact = false;
    juce::Colour silc = Colours::ink;

    // ---------------------------------------------------------------- maths
    static float lerp(float a, float b, float x) { return a + (b - a) * x; }
    static Pt mix(Pt a, Pt b, float x) { return { lerp(a.x, b.x, x), lerp(a.y, b.y, x) }; }
    static Pt add(Pt p, float dx, float dy) { return { p.x + dx, p.y + dy }; }
    static float easeOut(float x) { return 1.0f - std::pow(1.0f - x, 3.0f); }
    static float easeInOut(float x) { return x < 0.5f ? 4 * x * x * x : 1 - std::pow(-2 * x + 2, 3.0f) / 2; }
    static float easeBack(float x) { const float c = 1.6f; return 1 + (c + 1) * std::pow(x - 1, 3.0f) + c * std::pow(x - 1, 2.0f); }
    static float gauss(float x, float s) { return std::exp(-(x * x) / (s * s)); }
    static Pt ik(Pt s, Pt t, float l1, float l2, float bend)
    {
        const float dx = t.x - s.x, dy = t.y - s.y;
        const float d = juce::jlimit(std::abs(l1 - l2) + 0.01f, l1 + l2 - 0.01f, std::hypot(dx, dy));
        const float a = std::atan2(dy, dx), c = juce::jlimit(-1.0f, 1.0f, (l1 * l1 + d * d - l2 * l2) / (2 * l1 * d));
        const float ang = a + bend * std::acos(c);
        return { s.x + l1 * std::cos(ang), s.y + l1 * std::sin(ang) };
    }
    struct Rng { double s; explicit Rng(double seed) : s(std::fmod(std::floor(seed * 9301 + 49297), 233280.0)) {}
                 float operator()() { s = std::fmod(s * 9301 + 49297, 233280.0); return (float) (s / 233280.0); } };

    static float outTime(const Hit& h)  { return h.power ? 0.055f : 0.04f; }
    static float holdTime(const Hit& h) { return h.power ? 0.09f : 0.05f; }
    static float backTime(const Hit& h) { return h.power ? 0.22f : 0.17f; }
    static float ext(const Hit& h, float t)
    {
        if (! h.valid) return 0;
        const float u = t - h.time, o = outTime(h), d = holdTime(h), b = backTime(h);
        if (u < 0) return 0;
        if (u < o) return easeInOut(u / o) * 0.15f + easeOut(u / o) * 0.85f;
        if (u < o + d) return 1;
        if (u < o + d + b) return 1 - easeBack((u - o - d) / b);
        return 0;
    }

    // ---------------------------------------------------------------- bag shape
    static constexpr float bagPx = 94, bagPy = -14, bagTop = 112, bagBot = 252, bagHw = 12.5f;
    static float bagCX(const Bag& b, float y)
    {
        const float pin = juce::jlimit(0.0f, 1.0f, (y - bagTop) / 34.0f);
        return bagPx + (y - bagPy) * b.ang + b.B * (0.7f * gauss(y - b.hy, 26) + 0.3f * gauss(y - b.hy, 70)) * pin;
    }
    static float bagHW(const Bag& b, float y)
    {
        const float mid = (bagTop + bagBot) / 2, half = (bagBot - bagTop) / 2, d = std::abs(y - mid), r = 7;
        float w = bagHw * (1 + 0.018f * b.D * (1 - gauss(y - b.hy, 10)));
        if (d > half - r) { const float k = (d - (half - r)) / r; w *= std::sqrt(juce::jmax(0.0f, 1 - k * k)) * 0.55f + 0.45f * (1 - k); }
        return w;
    }
    static float bagLeft(const Bag& b, float y)  { return bagCX(b, y) - bagHW(b, y) + b.D * gauss(y - b.hy, 9.5f); }
    static float bagRight(const Bag& b, float y) { return bagCX(b, y) + bagHW(b, y) + b.D * 0.4f * gauss(y - b.hy, 15); }

    // ---------------------------------------------------------------- where everything is at animation time tt
    Pose pose(float tt) const
    {
        Pose p {};
        p.eF = ext(hitF, tt);
        p.eR = ext(hitR, tt);
        p.pR = hitR.valid && hitR.power;
        const float eF = p.eF, eR = p.eR;
        const bool pR = p.pR;
        const float calm = idle;
        p.calm = calm;
        const float toNext = hasPred ? pred - tt : 9.0f;
        const float ant = (toNext > 0 && toNext < 0.13f && eF < 0.05f && eR < 0.05f) ? easeOut(1 - toNext / 0.13f) : 0.0f;
        p.ant = ant;
        const float sway = 1.1f * std::sin(tt * 1.7f) + 0.6f * std::sin(tt * 3.13f + 0.7f) + calm * 1.1f * std::sin(tt * 0.73f);
        const float ph = hit.valid ? (tt - hit.time) / beatLen : tt * 1.9f;
        const float bounce = (1 - calm) * 1.5f * std::abs(std::sin(juce::MathConstants<float>::pi * ph))
                           + calm * 0.9f * std::abs(std::sin(tt * 2.3f + std::sin(tt * 0.61f) * 1.5f));
        const float roll = calm * std::pow(juce::jmax(0.0f, std::sin(tt * 0.9f)), 8.0f) * 2.5f;
        const float lunge = juce::jmax(eF * 4, eR * (pR ? 9.0f : 6.0f)) - ant * 2.2f;
        const float twist = eR * (pR ? 6.0f : 4.5f) - eF * 1.5f;
        const float lean = juce::jmax(eF * 3, eR * (pR ? 7.0f : 4.5f)) - ant * 1.5f;
        p.hip = { 27 + sway * 0.45f + lunge, 227.5f - bounce + eR * (pR ? 3.0f : 0.0f) };
        p.sh = { p.hip.x + 3.5f + lean + twist * 0.3f, p.hip.y - 36 + eR * (pR ? 2.0f : 0.0f) + ant * 0.8f };
        p.head = { p.sh.x + 5.5f + eF * 1.2f + eR * (pR ? 2.5f : 1.2f) + sway * 0.15f,
                   p.sh.y - 17 + std::sin(tt * 2.7f) * 0.4f * calm + eR * (pR ? 2.0f : 0.0f) + ant * 1.2f };
        p.fS = { p.sh.x + 8 + twist * 0.2f, p.sh.y + 1 - roll };
        p.rS = { p.sh.x - 8 + twist * 1.6f, p.sh.y - 1 + roll * 0.5f };
        const Pt fGuard { p.head.x + 12.5f + std::sin(tt * 2.1f) * 0.9f, p.head.y + 11.5f + std::sin(tt * 1.6f + 1) * 0.9f };
        const Pt rGuard { p.head.x + 4 + std::sin(tt * 1.8f + 2) * 0.6f, p.head.y + 16 };
        const float hy = bag.hy, tx = bagLeft(bag, hy) - 5.5f;
        p.fG = mix(fGuard, { tx, hy }, eF);
        p.rG = mix(rGuard, { tx - 0.5f, hy + 0.5f }, eR);
        if (ant > 0) { if (nextSide == 0) p.fG = add(p.fG, -3 * ant, ant); else p.rG = add(p.rG, -4.5f * ant, 1.5f * ant); }
        p.fE = ik(p.fS, p.fG, 16, 15.5f, 1);
        p.rE = ik(p.rS, p.rG, 16, 15.5f, 1);
        p.fAnk = { 47, FLOOR - 9 };
        p.rAnk = { 11 + eR * 3, FLOOR - 9 - eR * (pR ? 4.0f : 2.0f) };
        p.fHip = add(p.hip, 3, 2);
        p.rHip = add(p.hip, -3, 1);
        p.fK = ik(p.fHip, p.fAnk, 28, 27, -1);
        p.rK = ik(p.rHip, p.rAnk, 28, 27, 1);
        return p;
    }

    // ---------------------------------------------------------------- drawing helpers
    static void arcPts(juce::Path& path, Pt c, float r, float a0, float a1)
    {
        for (int i = 1; i <= 8; ++i) { const float a = lerp(a0, a1, i / 8.0f); path.lineTo(c.x + r * std::cos(a), c.y + r * std::sin(a)); }
    }
    // a tapered, slightly muscled limb from a to b
    static juce::Path seg(Pt a, Pt b, float w1, float w2, float b1, float b2)
    {
        const float dx = b.x - a.x, dy = b.y - a.y, l = juce::jmax(0.001f, std::hypot(dx, dy)), nx = -dy / l, ny = dx / l, an = std::atan2(ny, nx);
        const Pt m = mix(a, b, 0.42f);
        const float wm = (w1 + w2) / 4;
        const float pi = juce::MathConstants<float>::pi;
        juce::Path p;
        p.startNewSubPath(a.x + nx * w1 / 2, a.y + ny * w1 / 2);
        p.quadraticTo(m.x + nx * (wm + b1), m.y + ny * (wm + b1), b.x + nx * w2 / 2, b.y + ny * w2 / 2);
        arcPts(p, b, w2 / 2, an, an - pi);
        p.quadraticTo(m.x - nx * (wm + b2), m.y - ny * (wm + b2), a.x - nx * w1 / 2, a.y - ny * w1 / 2);
        arcPts(p, a, w1 / 2, an + pi, an);
        p.closeSubPath();
        return p;
    }
    static juce::Path poly(std::initializer_list<Pt> pts)
    {
        juce::Path p;
        bool first = true;
        for (auto q : pts) { if (first) p.startNewSubPath(q); else p.lineTo(q); first = false; }
        p.closeSubPath();
        return p;
    }
    static juce::Path circle(Pt c, float r) { juce::Path p; p.addEllipse(c.x - r, c.y - r, 2 * r, 2 * r); return p; }

    struct Part { juce::Path path; juce::Colour col, sh, line; float lw = 2.6f, dx = 1.7f; bool shade = true; };
    static Part part(juce::Path p, juce::Colour col, juce::Colour sh, float dx = 1.7f)
    { Part q; q.path = std::move(p); q.col = col; q.sh = sh; q.line = Colours::ink; q.dx = dx; return q; }
    static Part flat(juce::Path p, juce::Colour col, juce::Colour line, float lw)
    { Part q; q.path = std::move(p); q.col = col; q.line = line; q.lw = lw; q.shade = false; return q; }

    // one outline pass under the whole group, then the fills with a hard cel shadow (light from the upper right)
    void parts(juce::Graphics& g, const std::vector<Part>& list, bool sil) const
    {
        for (auto& q : list)
        {
            g.setColour(sil ? silc : q.line);
            g.strokePath(q.path, juce::PathStrokeType(q.lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        for (auto& q : list)
        {
            if (sil) { g.setColour(silc); g.fillPath(q.path); continue; }
            if (! q.shade) { g.setColour(q.col); g.fillPath(q.path); continue; }
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(q.path);
            g.setColour(q.sh);
            g.fillPath(q.path);
            g.setColour(q.col);
            g.fillPath(q.path, juce::AffineTransform::translation(q.dx, -1.9f));
        }
    }
    static void strokeLine(juce::Graphics& g, std::initializer_list<Pt> pts, juce::Colour c, float w)
    {
        juce::Path p;
        bool first = true;
        for (auto q : pts) { if (first) p.startNewSubPath(q); else p.lineTo(q); first = false; }
        g.setColour(c);
        g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    static inline const juce::Colour skin = Colours::bone, skinSh { 0xffbfae8c }, redSh { 0xffb7230f };

    void glove(juce::Graphics& g, Pt at, Pt from, bool sil, float r) const
    {
        const auto xf = juce::AffineTransform::rotation(std::atan2(at.y - from.y, at.x - from.x)).translated(at.x, at.y);
        juce::Path body;
        body.startNewSubPath(-r * 0.7f, -r * 0.8f);
        body.cubicTo(-r * 0.1f, -r * 1.25f, r * 1.2f, -r * 1.15f, r * 1.15f, -r * 0.05f);
        body.cubicTo(r * 1.12f, r * 0.95f, r * 0.2f, r * 1.05f, -r * 0.45f, r * 0.85f);
        body.cubicTo(-r * 0.95f, r * 0.7f, -r * 1.05f, -r * 0.45f, -r * 0.7f, -r * 0.8f);
        body.closeSubPath();
        juce::Path cuff;
        cuff.addRectangle(-r - 3.5f, -r * 0.62f, 4.5f, r * 1.24f);
        body.applyTransform(xf);
        cuff.applyTransform(xf);
        parts(g, { part(cuff, Colours::bone, skinSh, 1.2f), part(body, Colours::red, redSh, 1.6f) }, sil);
        if (sil) return;
        juce::Path thumb;
        thumb.startNewSubPath(r * 0.15f, r * 0.2f);
        thumb.quadraticTo(r * 0.65f, r * 0.45f, r * 0.25f, r * 0.8f);
        g.setColour(Colours::ink);
        g.strokePath(thumb, juce::PathStrokeType(1.0f), xf);
        juce::Path shine;
        shine.startNewSubPath(r * 0.25f + r * 0.6f * std::cos(-2.0f), -r * 0.2f + r * 0.6f * std::sin(-2.0f));
        arcPts(shine, { r * 0.25f, -r * 0.2f }, r * 0.6f, -2.0f, -0.7f);
        g.setColour(Colours::bone.withAlpha(0.85f));
        g.strokePath(shine, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), xf);
    }

    // hand-wrap tails that trail behind a glove, taken from where the glove was a moment ago
    void wraps(juce::Graphics& g, int which, bool sil) const
    {
        Pt pts[5];
        for (int k = 0; k < 5; ++k)
        {
            const auto q = pose(t - k * 0.02f);
            const Pt gl = which ? q.rG : q.fG, e = which ? q.rE : q.fE;
            const float d = juce::jmax(0.001f, gl.getDistanceFrom(e));
            pts[k] = { gl.x - (gl.x - e.x) / d * 12 - k * 1.2f, gl.y - (gl.y - e.y) / d * 12 + k * k * 0.35f + std::sin(t * 9 + k + which) * 0.5f * k };
        }
        for (int off : { 0, 2 })
        {
            juce::Path p;
            p.startNewSubPath(pts[0].x, pts[0].y + off * 0.5f);
            for (int i = 1; i < 4; ++i)
            {
                const Pt m = mix(pts[i], pts[i + 1], 0.5f);
                p.quadraticTo(pts[i].x, pts[i].y + off * i * 0.4f, m.x, m.y + off * i * 0.4f);
            }
            g.setColour(sil ? silc : Colours::bone);
            g.strokePath(p, juce::PathStrokeType(off ? 1.0f : 1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    void boot(juce::Graphics& g, Pt a, bool sil) const
    {
        const Pt f { a.x, FLOOR };
        juce::Path b;
        b.startNewSubPath(a.x - 4.5f, a.y - 5);
        b.lineTo(a.x + 4, a.y - 5);
        b.lineTo(a.x + 4.5f, f.y - 5);
        b.quadraticTo(f.x + 12, f.y - 5, f.x + 12, f.y - 1);
        b.lineTo(f.x + 12, f.y);
        b.lineTo(f.x - 5.5f, f.y);
        b.closeSubPath();
        parts(g, { part(b, Colours::red, redSh, 1.2f) }, sil);
        if (sil) return;
        juce::Path laces;
        for (int i = 0; i < 3; ++i) { laces.startNewSubPath(a.x - 2, a.y - 3 + i * 3.0f); laces.lineTo(a.x + 3.5f, a.y - 2 + i * 3.0f); }
        g.setColour(Colours::bone);
        g.strokePath(laces, juce::PathStrokeType(0.8f));
        g.fillRect(f.x - 5.5f, f.y - 2, 17.5f, 2.0f);
        g.setColour(Colours::ink);
        g.fillRect(a.x - 4.5f, a.y - 6, 9.0f, 2.2f);
    }

    void leg(juce::Graphics& g, Pt hipP, Pt knee, Pt ank, bool front, bool sil) const
    {
        const Pt tr = mix(hipP, knee, 0.42f);
        parts(g, { part(seg(mix(hipP, knee, 0.35f), knee, 10, 7.5f, front ? 0.8f : 0.5f, 0.4f), skin, skinSh),
                   part(seg(knee, ank, 7.2f, 4.8f, front ? 1.4f : 0.8f, 0.3f), skin, skinSh),
                   flat(seg(hipP, tr, 11.5f, 11, 0.5f, 0.7f), Colours::ink, Colours::bone, 2.0f) }, sil);
        if (! sil)
        {
            const float d = std::atan2(tr.y - hipP.y, tr.x - hipP.x), nx = std::cos(d - 1.57f) * 4.5f, ny = std::sin(d - 1.57f) * 4.5f;
            strokeLine(g, { { hipP.x - nx, hipP.y - ny }, { tr.x - nx, tr.y - ny } }, Colours::red, 1.6f);
            juce::Path kn;
            kn.startNewSubPath(knee.x + 1 + 1.6f * std::cos(-1.0f), knee.y + 1.6f * std::sin(-1.0f));
            arcPts(kn, { knee.x + 1, knee.y }, 1.6f, -1.0f, 1.2f);
            g.setColour(Colours::ink);
            g.strokePath(kn, juce::PathStrokeType(0.7f));
        }
        boot(g, ank, sil);
    }

    void arm(juce::Graphics& g, Pt s, Pt e, Pt gl, bool front, bool power, bool sil) const
    {
        const float r = power ? 10.0f : front ? 8.6f : 9.0f;
        const Pt wrist = mix(e, gl, 0.6f);
        parts(g, { part(circle(s, front ? 5.0f : 4.6f), skin, skinSh),
                   part(seg(s, e, front ? 8.0f : 7.4f, 6, 1.2f, front ? 2.0f : 1.6f), skin, skinSh),
                   part(seg(e, wrist, 6.4f, 5.2f, 0.9f, 0.7f), skin, skinSh) }, sil);
        glove(g, gl, e, sil, r);
    }

    void drawHead(juce::Graphics& g, const Pose& p, bool sil) const
    {
        const Pt h = p.head, S = p.sh;
        juce::Path hood;   // hood up: rounded, peaked at the front, with a short collar on the neck
        hood.startNewSubPath(h.x + 6.5f, h.y - 9.5f);
        hood.cubicTo(h.x + 1, h.y - 13.5f, h.x - 9, h.y - 12, h.x - 10.5f, h.y - 3);
        hood.cubicTo(h.x - 11.5f, h.y + 4, h.x - 8, h.y + 9, S.x - 3, S.y - 2);
        hood.lineTo(S.x + 6, S.y - 2);
        hood.quadraticTo(h.x + 4, h.y + 10, h.x + 3.5f, h.y + 7);
        hood.lineTo(h.x + 2, h.y + 1);
        hood.quadraticTo(h.x + 2, h.y - 6, h.x + 6.5f, h.y - 9.5f);
        hood.closeSubPath();
        juce::Path face;
        face.startNewSubPath(h.x + 2, h.y - 7.5f);
        face.quadraticTo(h.x + 8, h.y - 9.5f, h.x + 9.5f, h.y - 3);
        face.lineTo(h.x + 11.5f, h.y + 1.5f);
        face.lineTo(h.x + 9.6f, h.y + 2.6f);
        face.quadraticTo(h.x + 10.6f, h.y + 7, h.x + 8, h.y + 8.6f);
        face.quadraticTo(h.x + 4.5f, h.y + 9.6f, h.x + 2, h.y + 7);
        face.closeSubPath();
        parts(g, { part(face, skin, skinSh, 1.0f), part(hood, Colours::red, redSh, 1.6f) }, sil);
        if (sil)
        {
            g.setColour(silc == Colours::ink ? Colours::bone : Colours::red);
            g.fillPath(poly({ { h.x + 4.6f, h.y - 3.4f }, { h.x + 9.4f, h.y - 2.2f }, { h.x + 5, h.y - 1.6f } }));
            return;
        }
        // shadow of the hood across the eyes
        juce::Path shade;
        shade.startNewSubPath(h.x + 2, h.y - 8);
        shade.quadraticTo(h.x + 8, h.y - 10, h.x + 10.2f, h.y - 2);
        shade.quadraticTo(h.x + 6, h.y - 0.5f, h.x + 2.2f, h.y + 1);
        shade.closeSubPath();
        g.setColour(Colours::ink.withAlpha(0.9f));
        g.fillPath(shade);
        // eye: a slanted slit, red and streaking when he loads the power shot
        const bool hot = (p.pR && p.eR > 0.05f) || (nextPower && p.ant > 0.1f);
        const bool blink = p.calm > 0.5f && std::fmod(t, 3.7f) < 0.1f;
        if (blink) { g.setColour(Colours::bone); g.fillRect(h.x + 5.2f, h.y - 2.6f, 4.0f, 0.7f); }
        else
        {
            g.setColour(hot ? Colours::red : Colours::bone);
            g.fillPath(poly({ { h.x + 4.6f, h.y - 3.8f }, { h.x + 9.6f, h.y - 2.4f }, { h.x + 9, h.y - 1.4f }, { h.x + 5, h.y - 2.3f } }));
            if (hot) strokeLine(g, { { h.x + 4.6f, h.y - 3.2f }, { h.x - 3 - p.eR * 6, h.y - 4.4f } }, Colours::red, 0.9f);
        }
        // the grin: wide; it opens into a roar on the power shot
        const bool roar = p.pR && p.eR > 0.3f;
        const float lo = roar ? 7.8f : 6.2f;
        juce::Path mouth;
        mouth.startNewSubPath(h.x + 3.6f, h.y + 3.4f);
        mouth.quadraticTo(h.x + 7.2f, h.y + lo + 1.2f, h.x + 10.4f, h.y + 2.6f);
        mouth.quadraticTo(h.x + 7, h.y + 4.6f, h.x + 3.6f, h.y + 3.4f);
        mouth.closeSubPath();
        g.setColour(roar ? Colours::ink : Colours::bone);
        g.fillPath(mouth);
        g.setColour(Colours::ink);
        g.strokePath(mouth, juce::PathStrokeType(0.7f));
        if (roar)
        {
            juce::Path teeth;
            teeth.startNewSubPath(h.x + 4.4f, h.y + 3.8f);
            teeth.quadraticTo(h.x + 7, h.y + 5, h.x + 9.8f, h.y + 3.1f);
            teeth.lineTo(h.x + 9.6f, h.y + 4);
            teeth.quadraticTo(h.x + 7, h.y + 5.8f, h.x + 4.6f, h.y + 4.5f);
            teeth.closeSubPath();
            g.setColour(Colours::bone);
            g.fillPath(teeth);
        }
        else
        {
            juce::Path lip;
            lip.startNewSubPath(h.x + 4.4f, h.y + 4.1f);
            lip.quadraticTo(h.x + 7.2f, h.y + 5.6f, h.x + 9.9f, h.y + 3.3f);
            g.strokePath(lip, juce::PathStrokeType(0.7f));
        }
        // plaster on the bridge of the nose
        g.setColour(Colours::bone);
        juce::Path plaster;
        plaster.addRectangle(-1.3f, -0.6f, 2.6f, 1.2f);
        g.fillPath(plaster, juce::AffineTransform::rotation(0.5f).translated(h.x + 10.2f, h.y - 0.2f));
    }

    void drawBoxer(juce::Graphics& g, const Pose& p, bool sil) const
    {
        const bool crossOver = p.eR > 0.3f;   // a thrown cross comes across the body, in front of it
        leg(g, p.rHip, p.rK, p.rAnk, false, sil);
        if (! crossOver) { wraps(g, 1, sil); arm(g, p.rS, p.rE, p.rG, false, p.pR, sil); }

        // body: trunks, sleeveless red hoodie, front leg
        const Pt h = p.hip, S = p.sh, fS = p.fS, rS = p.rS, wst { h.x + 2 + (S.x - h.x) * 0.25f, h.y - 11 };
        juce::Path torso;
        torso.startNewSubPath(rS.x - 2.5f, rS.y - 3);
        torso.quadraticTo(S.x, S.y - 6.5f, fS.x + 2.5f, fS.y - 3.5f);
        torso.quadraticTo(fS.x + 6, fS.y + 3, fS.x + 4, fS.y + 12);
        torso.quadraticTo(wst.x + 6, wst.y - 2, wst.x + 5.5f, wst.y + 3);
        torso.lineTo(h.x + 7, h.y - 3);
        torso.lineTo(h.x - 7, h.y - 3);
        torso.lineTo(wst.x - 6.5f, wst.y + 2);
        torso.quadraticTo(rS.x - 4, rS.y + 12, rS.x - 5, rS.y + 3);
        torso.quadraticTo(rS.x - 5, rS.y - 1, rS.x - 2.5f, rS.y - 3);
        torso.closeSubPath();
        auto waist = poly({ { h.x - 8, h.y - 4 }, { h.x + 8, h.y - 4 }, { h.x + 8.5f, h.y + 5 }, { h.x - 8.5f, h.y + 5 } });
        parts(g, { flat(waist, Colours::ink, Colours::bone, 2.0f), part(torso, Colours::red, redSh, 2.0f) }, sil);
        if (! sil)
        {
            g.setColour(Colours::bone);
            g.fillRect(h.x - 8, h.y - 4.5f, 16.2f, 1.8f);
            juce::Path zip, chest, pocket;
            zip.startNewSubPath(S.x + 2.5f, S.y - 3.5f);
            zip.quadraticTo(S.x + 5.5f, S.y + 10, h.x + 4, h.y - 3);
            chest.startNewSubPath(fS.x + 3.5f, fS.y + 8);
            chest.quadraticTo(S.x + 3, S.y + 12, S.x - 2, S.y + 9);
            pocket.startNewSubPath(h.x - 5, h.y - 3.5f);
            pocket.quadraticTo(wst.x, wst.y - 4, wst.x + 5, wst.y - 1);
            g.setColour(Colours::ink);
            g.strokePath(zip, juce::PathStrokeType(0.8f));
            g.strokePath(chest, juce::PathStrokeType(0.8f));
            g.setColour(redSh);
            g.strokePath(pocket, juce::PathStrokeType(1.1f));
            const float sw = std::sin(t * 4) * 0.7f;
            strokeLine(g, { { S.x + 3, S.y - 2.5f }, { S.x + 4.1f + sw, S.y + 6.5f } }, Colours::bone, 0.75f);
            strokeLine(g, { { S.x + 5.2f, S.y - 2.9f }, { S.x + 6.5f + sw, S.y + 6 } }, Colours::bone, 0.75f);
        }
        leg(g, p.fHip, p.fK, p.fAnk, true, sil);
        drawHead(g, p, sil);
        if (crossOver) { wraps(g, 1, sil); arm(g, p.rS, p.rE, p.rG, false, p.pR, sil); }
        wraps(g, 0, sil);
        arm(g, p.fS, p.fE, p.fG, true, false, sil);
        if (! sil)
        {   // ragged armhole over the front shoulder
            juce::Path rag;
            rag.startNewSubPath(fS.x - 4.5f, fS.y - 4.6f);
            rag.quadraticTo(fS.x + 1, fS.y - 7, fS.x + 5, fS.y - 3.5f);
            for (auto q : { Pt { 3.6f, -1.6f }, Pt { 2, -2.8f }, Pt { 0, -1.2f }, Pt { -1.6f, -2.8f }, Pt { -3.5f, -1.4f } }) rag.lineTo(fS.x + q.x, fS.y + q.y);
            rag.closeSubPath();
            g.setColour(Colours::red);
            g.fillPath(rag);
            g.setColour(Colours::ink);
            g.strokePath(rag, juce::PathStrokeType(0.8f));
        }
    }

    void drawBag(juce::Graphics& g, bool sil) const
    {
        const Bag& b = bag;
        constexpr int N = 48;
        float ys[N + 1];
        for (int i = 0; i <= N; ++i) ys[i] = lerp(bagTop, bagBot, i / (float) N);

        // chain from the top of the bag to the hook above the panel
        const Pt tc { bagCX(b, bagTop), bagTop }, hook { bagPx, bagPy };
        const auto chainCol = sil ? silc : juce::Colour(0xff8c7d6c);
        const int n = (int) (tc.getDistanceFrom(hook) / 7.0f);
        const float a = std::atan2(tc.y - hook.y, tc.x - hook.x);
        g.setColour(chainCol);
        for (int i = 0; i < n; ++i)
        {
            const Pt q = mix(hook, tc, (i + 0.5f) / n);
            const float rx = i % 2 ? 1.2f : 2.2f;
            juce::Path link;
            link.addEllipse(-rx, -3.4f, 2 * rx, 6.8f);
            g.strokePath(link, juce::PathStrokeType(1.5f), juce::AffineTransform::rotation(a - juce::MathConstants<float>::halfPi).translated(q.x, q.y));
        }
        for (float k : { -0.6f, 0.6f }) strokeLine(g, { { tc.x + k * 6, tc.y + 2 }, { tc.x, tc.y - 9 } }, chainCol, 1.1f);

        juce::Path shape;
        shape.startNewSubPath(bagLeft(b, ys[0]), ys[0]);
        for (int i = 1; i <= N; ++i) shape.lineTo(bagLeft(b, ys[i]), ys[i]);
        for (int i = N; i >= 0; --i) shape.lineTo(bagRight(b, ys[i]), ys[i]);
        shape.closeSubPath();
        parts(g, { part(shape, Colours::red, redSh, 3.2f) }, sil);
        if (sil) return;

        // the dent: shade it, crease the leather above and below
        if (b.D > 0.6f)
        {
            const float k = juce::jlimit(0.0f, 1.0f, b.D / 12.0f), ex = bagLeft(b, b.hy);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(shape);
            g.setColour(Colours::ink.withAlpha(0.45f * k));
            const float rx = 4 + b.D * 0.35f, ry = 9 + b.D * 0.4f;
            g.fillEllipse(ex + 1 - rx, b.hy - ry, 2 * rx, 2 * ry);
            g.setColour(Colours::ink.withAlpha(0.8f * k));
            for (int sgn : { -1, 1 })
                for (int j = 0; j < 3; ++j)
                {
                    const float y = b.hy + sgn * (10 + j * 4), x0 = bagLeft(b, y);
                    juce::Path c;
                    c.startNewSubPath(x0 + 1, y);
                    c.quadraticTo(x0 + 5 + b.D * 0.3f, y - sgn * 2, x0 + 9 + j * 2, y - sgn * (1 + j));
                    g.strokePath(c, juce::PathStrokeType(0.9f));
                }
        }
        // bone bands, seam and shine follow the bend
        g.setColour(Colours::bone);
        for (float y0 : { bagTop + 12, bagBot - 22 })
            g.fillPath(poly({ { bagLeft(b, y0) + 0.8f, y0 }, { bagRight(b, y0) - 0.8f, y0 }, { bagRight(b, y0 + 5) - 0.8f, y0 + 5 }, { bagLeft(b, y0 + 5) + 0.8f, y0 + 5 } }));
        juce::Path seam, shine;
        for (int i = 0; i <= N; ++i)
        {
            const float y = ys[i], x = bagCX(b, y) + bagHW(b, y) * 0.45f + b.D * 0.25f * gauss(y - b.hy, 14);
            if (i == 0) seam.startNewSubPath(x, y); else seam.lineTo(x, y);
        }
        for (int i = 6; i < N - 8; ++i) { const float x = bagRight(b, ys[i]) - 3.2f; if (i == 6) shine.startNewSubPath(x, ys[i]); else shine.lineTo(x, ys[i]); }
        g.setColour(Colours::ink.withAlpha(0.45f));
        g.strokePath(seam, juce::PathStrokeType(0.9f));
        g.setColour(Colours::bone.withAlpha(0.35f));
        g.strokePath(shine, juce::PathStrokeType(1.6f));
        g.setColour(Colours::ink);
        const float tw = bagHW(b, bagTop + 3) - 1;
        g.fillEllipse(tc.x - tw, bagTop + 1.5f - 2.2f, 2 * tw, 4.4f);
    }

    static void rays(juce::Graphics& g, float cx, float cy, juce::Colour col, int n, float inner, double seed, bool thick)
    {
        Rng r(seed);
        juce::Path p;
        for (int i = 0; i < n; ++i)
        {
            const float a = i / (float) n * juce::MathConstants<float>::twoPi + r() * 0.12f;
            const float w = (thick ? 0.05f : 0.025f) + r() * (thick ? 0.06f : 0.03f), r0 = inner + r() * 18, r1 = 420;
            p.startNewSubPath(cx + std::cos(a) * r0, cy + std::sin(a) * r0);
            p.lineTo(cx + std::cos(a - w) * r1, cy + std::sin(a - w) * r1);
            p.lineTo(cx + std::cos(a + w) * r1, cy + std::sin(a + w) * r1);
            p.closeSubPath();
        }
        g.setColour(col);
        g.fillPath(p);
    }
    static void burst(juce::Graphics& g, float cx, float cy, float rad, juce::Colour col, double seed)
    {
        Rng r(seed);
        juce::Path p;
        for (int i = 0; i < 18; ++i)
        {
            const float a = i / 18.0f * juce::MathConstants<float>::twoPi, rr = i % 2 ? rad * 0.45f : rad * (0.8f + r() * 0.5f);
            if (i == 0) p.startNewSubPath(cx + std::cos(a) * rr, cy + std::sin(a) * rr); else p.lineTo(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
        }
        p.closeSubPath();
        g.setColour(col);
        g.fillPath(p);
    }

    // ---------------------------------------------------------------- one frame of the panel
    void render(juce::Graphics& g)
    {
        const auto p = pose(t);
        const float lr = land.valid ? rt - land.rt : 9.0f;
        const bool pw = land.valid && land.power;
        const float hx = land.x, hy = land.y;
        impact = land.valid && lr >= 0 && (pw ? lr < 0.12f : lr < 0.05f);
        const bool flip = pw && lr >= 0.06f;

        g.setColour(Colours::ink);
        g.fillRect(0.0f, 0.0f, W, H);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(0, 0, (int) W, (int) H);
            // camera: a short punch-in on the hit while time is slowed, then a few hard knocks on the power shot
            if (land.valid && lr >= 0 && lr < 0.6f)
            {
                const float env = lr < 0.03f ? lr / 0.03f : std::exp(-(lr - 0.03f) / (pw ? 0.16f : 0.1f));
                const float z = 1 + (pw ? 0.11f : 0.045f) * env;
                auto xf = juce::AffineTransform::translation(-hx, -hy).scaled(z).translated(hx, hy);
                if (pw && lr > 0.12f && lr < 0.36f)
                {
                    Rng r(std::floor(lr * 30) * 7 + 3);
                    const float a = 2.6f * (1 - (lr - 0.12f) / 0.24f);
                    xf = xf.translated((r() - 0.5f) * 2 * a, (r() - 0.5f) * 2 * a * 0.7f);
                }
                g.addTransform(xf);
            }
            if (impact)
            {
                g.setColour(pw ? (flip ? Colours::ink : Colours::red) : Colours::bone);
                g.fillRect(-20.0f, -20.0f, W + 40, H + 40);
                rays(g, hx, hy, pw ? (flip ? Colours::red : Colours::bone) : Colours::ink, pw ? 46 : 30, pw ? 10.0f : 16.0f, std::floor(land.rt * 10), pw);
                if (pw) burst(g, hx, hy, flip ? 34.0f : 30.0f, flip ? Colours::red : Colours::bone, 3);
                silc = flip ? Colours::bone : Colours::ink;
                drawBag(g, true);
                drawBoxer(g, p, true);
                silc = Colours::ink;
            }
            else
            {
                if (land.valid && lr < (pw ? 0.5f : 0.3f))
                {
                    const float al = juce::jlimit(0.0f, 1.0f, 1 - (lr - 0.05f) / (pw ? 0.45f : 0.25f)) * 0.9f;
                    rays(g, hx, hy, (pw ? juce::Colour(0xff5a1a10) : Colours::track).withMultipliedAlpha(al), 28, 18, std::floor(land.rt * 10), pw);
                }
                g.setColour(Colours::bone.withAlpha(0.25f));
                g.fillRect(4.0f, FLOOR, W - 8, 1.6f);
                drawBag(g, false);
                drawBoxer(g, p, false);
                g.setColour(Colours::bone);
                for (auto& d : drops)
                {
                    juce::Path e;
                    e.addEllipse(-1.2f, -1.9f, 2.4f, 3.8f);
                    g.fillPath(e, juce::AffineTransform::rotation(std::atan2(d.vy, d.vx) + 1.57f).translated(d.x, d.y));
                }
            }
        }
        // combo multiplier, top left, outside the camera move
        if (combo > 0 && comboAlpha > 0)
        {
            const bool big = pw && lr < 0.5f;
            juce::Graphics::ScopedSaveState s(g);
            g.addTransform(juce::AffineTransform::scale(1 + comboPop * 0.45f).rotated(big ? -0.12f : -0.05f).translated(7, 44));
            g.setColour((impact && ! pw ? Colours::ink : Colours::bone).withMultipliedAlpha(comboAlpha));
            g.setFont(Fonts::type(9.0f));
            g.drawText("COMBO", 1, -31, 60, 10, juce::Justification::bottomLeft);
            juce::GlyphArrangement ga;
            ga.addLineOfText(Fonts::anton(26.0f), "x" + juce::String(combo), 0, 0);
            juce::Path txt;
            ga.createPath(txt);
            g.setColour(Colours::ink.withMultipliedAlpha(comboAlpha));
            g.strokePath(txt, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour((big ? Colours::red : Colours::bone).withMultipliedAlpha(comboAlpha));
            g.fillPath(txt);
        }
    }
};

} // namespace kgui
