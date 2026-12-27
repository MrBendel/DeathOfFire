#include "dof_level_gen.h"

#include "dof_level_paint.h"
#include "dof_tilekit.h"

#include "bn_bg_palette_item.h"
#include "bn_bg_palette_ptr.h"
#include "bn_math.h"
#include "bn_memory.h"
#include "bn_regular_bg_map_item.h"
#include "bn_regular_bg_map_ptr.h"
#include "bn_regular_bg_tiles_ptr.h"
#include "bn_span.h"

namespace dof
{
    level_probe_t level_probe;

    namespace level
    {
        namespace
        {
            constexpr int cells = size * size;
            constexpr int first = 4, side = 12;     // templates are drawn on a 12x12 square
            constexpr int far = 255;

            struct plan_t
            {
                level_cell grid[cells];
                level_layout layout;
                uint16_t hero, exit, middle;
                uint8_t trees;      // 0: small ones only, 1: with very tall ones, 2: tall and broad
            };

            const tilekit* kit = nullptr;
            BN_DATA_EWRAM_BSS plan_t plan;
            // Walking distance from the hero. One map is in use while update()
            // fills the other, a part each frame.
            BN_DATA_EWRAM_BSS uint8_t dist_maps[2][cells];
            uint8_t* dist = dist_maps[0];
            BN_DATA_EWRAM_BSS uint16_t queue[cells];
            int dist_from = -1;
            int wanted_from = -1;       // the hero's cell, when the map needs redoing
            int filling_from = -1;      // the cell being worked on, or -1
            int fill_at = 0, fill_count = 0;

            struct random_t
            {
                unsigned state;
                unsigned next()
                {
                    state ^= state << 13;
                    state ^= state >> 17;
                    state ^= state << 5;
                    return state >> 4;
                }
                int below(int n) { return int(next() % unsigned(n)); }
                int between(int a, int b) { return a + below(b - a + 1); }
                bool chance(int percent) { return below(100) < percent; }
            };

            constexpr int8_t side_u[4] = { -1, 0, 1, 0 };       // NW, NE, SE, SW on screen
            constexpr int8_t side_v[4] = { 0, -1, 0, 1 };

            bool inside(int u, int v)
            {
                return unsigned(u) < unsigned(size) && unsigned(v) < unsigned(size);
            }

            bool is_floor(level_cell c)
            {
                return c >= level_cell::ground;
            }

            bool is_bridge(level_cell c)
            {
                return c == level_cell::bridge_u || c == level_cell::bridge_v;
            }

            // Walking distance from a cell to every other one. Returns the
            // number of cells reached; queue holds them nearest first.
            int flood(int from)
            {
                filling_from = wanted_from = -1;    // it shares the queue
                bn::memory::set_bytes(far, cells, dist);
                dist[from] = 0;
                queue[0] = uint16_t(from);
                int count = 1;
                for(int i = 0; i < count; ++i)
                {
                    int c = queue[i];
                    int u = c % size, v = c / size;
                    for(int s = 0; s < 4; ++s)
                    {
                        int nu = u + side_u[s], nv = v + side_v[s];
                        if(! walkable(nu, nv)) continue;
                        int n = nv * size + nu;
                        if(dist[n] != far) continue;
                        dist[n] = uint8_t(dist[c] + 1);
                        queue[count++] = uint16_t(n);
                    }
                }
                dist_from = from;
                return count;
            }

            bool open_all_round(int u, int v)
            {
                for(int dv = -1; dv <= 1; ++dv)
                {
                    for(int du = -1; du <= 1; ++du)
                    {
                        if(! walkable(u + du, v + dv) || is_bridge(at(u + du, v + dv))) return false;
                    }
                }
                return true;
            }

            // ------------------------------------------------------ templates

            // Draws on the 12x12 square (13x13 for arenas), turned and mirrored as the room asks.
            struct pen
            {
                bool swap, flip_u, flip_v;
                int across = side;

                level_cell& cell(int a, int b) const
                {
                    int u = swap ? b : a, v = swap ? a : b;
                    if(flip_u) u = across - 1 - u;
                    if(flip_v) v = across - 1 - v;
                    return plan.grid[(v + first) * size + u + first];
                }

                void rect(int a0, int b0, int a1, int b1, level_cell c) const
                {
                    for(int b = b0; b <= b1; ++b)
                    {
                        for(int a = a0; a <= a1; ++a) cell(a, b) = c;
                    }
                }

                void bridge(int a0, int b0, int a1, int b1, bool along_a) const
                {
                    rect(a0, b0, a1, b1, along_a != swap ? level_cell::bridge_u : level_cell::bridge_v);
                }
            };

            void draw_bend(const pen& p, random_t& r)
            {
                int wide = r.between(4, 5), deep = r.between(4, 5);
                p.rect(0, 0, wide - 1, 11, level_cell::ground);
                p.rect(0, 12 - deep, 11, 11, level_cell::ground);
                if(r.chance(50))
                {
                    p.rect(1, 9, 2, 10, level_cell::stone);     // old paving on the corner
                }
                else
                {
                    p.rect(wide, 11 - deep, wide + 1, 11 - deep, level_cell::ground);   // cut the inside corner
                }
            }

            void draw_hall(const pen& p, random_t& r)
            {
                int deep_a = r.between(3, 4), deep_b = r.between(3, 4);
                int width = r.between(2, 4), at = r.between(3, 9 - width);
                p.rect(0, r.between(0, 1), deep_a - 1, 11 - r.between(0, 1), level_cell::ground);
                p.rect(12 - deep_b, r.between(0, 1), 11, 11 - r.between(0, 1), level_cell::ground);
                if(r.chance(45))
                {
                    // The corridor runs between two pools, or over a bridge.
                    p.rect(deep_a, 1, 11 - deep_b, 10, level_cell::water);
                    if(r.chance(50))
                    {
                        p.bridge(deep_a, at, 11 - deep_b, at, true);
                        if(width > 2) p.bridge(deep_a, at + 3, 11 - deep_b, at + 3, true);
                        return;
                    }
                }
                p.rect(deep_a, at, 11 - deep_b, at + width - 1, r.chance(35) ? level_cell::stone : level_cell::ground);
            }

            void draw_courtyard(const pen& p, random_t& r)
            {
                p.rect(0, 0, 11, 11, level_cell::ground);
                p.rect(2, 2, 9, 9, level_cell::water);
                p.rect(3, 3, 8, 8, level_cell::stone);
                // Ways in: always two on opposite sides, sometimes three or four.
                int ways = r.between(2, 4), gap = r.between(4, 6);
                p.rect(2, gap, 2, gap + 1, level_cell::stone);
                p.rect(9, gap, 9, gap + 1, level_cell::stone);
                gap = r.between(4, 6);
                if(ways > 2) p.rect(gap, 2, gap + 1, 2, level_cell::stone);
                if(ways > 3) p.rect(gap, 9, gap + 1, 9, level_cell::stone);
                if(r.chance(40)) p.rect(5, 5, 6, 6, level_cell::water);     // a well in the court
            }

            void draw_islands(const pen& p, random_t& r)
            {
                p.rect(0, 0, 11, 11, level_cell::water);
                int cut_a = r.between(4, 6), cut_b = r.between(4, 6);   // first water column and row
                int moat = kit->gorge ? 1 : 2;      // cliffs all round the outside cost too many tiles
                int a0[2] = { r.below(moat), cut_a + 2 }, a1[2] = { cut_a - 1, 11 - r.below(moat) };
                int b0[2] = { r.below(moat), cut_b + 2 }, b1[2] = { cut_b - 1, 11 - r.below(moat) };
                bool three = r.chance(35);      // one long island instead of two
                for(int j = 0; j < 2; ++j)
                {
                    for(int i = 0; i < 2; ++i)
                    {
                        p.rect(a0[i], b0[j], a1[i], b1[j], level_cell::ground);
                    }
                }
                if(three) p.rect(cut_a, b0[1], cut_a + 1, b1[1], level_cell::ground);
                // Four crossings make a loop; leave one out now and then.
                int missing = three || r.chance(50) ? -1 : r.below(4);
                for(int j = 0; j < 2; ++j)
                {
                    if(missing == j || (three && j == 1)) continue;
                    int b = r.between(b0[j] + 1, b1[j] - 1);
                    p.bridge(cut_a, b, cut_a + 1, b, true);
                }
                for(int i = 0; i < 2; ++i)
                {
                    if(missing == 2 + i) continue;
                    int a = r.between(a0[i] + 1, a1[i] - 1);
                    p.bridge(a, cut_b, a, cut_b + 1, false);
                }
            }

            void draw_crossroads(const pen& p, random_t& r)
            {
                int across = r.between(3, 4), down = r.between(3, 4);
                p.rect(0, 4, 11, 3 + across, level_cell::ground);
                p.rect(4, 0, 3 + down, 11, level_cell::ground);
                p.rect(3, 3, 8, 8, level_cell::ground);
                p.rect(4, 4, 7, 7, level_cell::stone);
                if(r.chance(50))
                {
                    p.rect(0, 3, 2, 8, level_cell::ground);     // one arm opens into a clearing
                }
                else
                {
                    p.rect(0, 0, 2, 2, level_cell::water);
                    p.rect(9, 9, 11, 11, level_cell::water);
                }
            }

            void draw_switchback(const pen& p, random_t& r)
            {
                level_cell between = r.chance(55) ? level_cell::water : level_cell::border;
                p.rect(0, 0, 11, 11, level_cell::ground);
                p.rect(0, 3, 8, 3, between);
                p.rect(3, 8, 11, 8, between);
                if(between == level_cell::water && r.chance(50))
                {
                    int a = r.between(1, 3);
                    p.bridge(a, 3, a, 3, false);        // a short cut
                }
            }

            void draw_lake(const pen& p, random_t& r)
            {
                p.rect(0, 0, 11, 11, level_cell::ground);
                p.rect(3, 3, 8, 8, level_cell::water);
                p.rect(5, 5, 6, 6, level_cell::stone);
                int b = r.between(5, 6);
                p.bridge(3, b, 4, b, true);
                if(r.chance(60)) p.bridge(7, b, 8, b, true);
            }

            void draw_gorge(const pen& p, random_t& r)
            {
                p.rect(0, 0, 11, 11, level_cell::ground);
                int from = 4, to = r.between(6, 7);
                p.rect(from, 0, to, 11, level_cell::water);
                int one = r.between(1, 2), two = r.between(7, 9);
                p.rect(from, one, to, one + 1, level_cell::stone);
                p.rect(from, two, to, two + 1, level_cell::stone);
                // Old courts face each other across the drop.
                int b = r.between(1, 7);
                p.rect(1, b, 3, b + 2, level_cell::stone);
                b = r.between(1, 7);
                p.rect(to + 1, b, to + 3, b + 2, level_cell::stone);
            }

            // ---------------------------------------------------- boss arenas
            //
            // Drawn on 13x13 so there's a middle cell for the boss: (6, 6).

            constexpr int arena_side = 13;

            // A rectangle with its corners cut off.
            void octagon(const pen& p, int a0, int b0, int a1, int b1, int cut, level_cell c)
            {
                for(int b = b0; b <= b1; ++b)
                {
                    for(int a = a0; a <= a1; ++a)
                    {
                        if(bn::min(a - a0, a1 - a) + bn::min(b - b0, b1 - b) >= cut) p.cell(a, b) = c;
                    }
                }
            }

            // Thornhide charges in straight lines: nothing in the way.
            void arena_forest(const pen& p, random_t& r)
            {
                int trim = r.below(2);
                octagon(p, trim, 0, 12 - trim, 12, r.between(2, 4), level_cell::ground);
                if(r.chance(50)) octagon(p, 4, 4, 8, 8, 1, level_cell::stone);
                else octagon(p, 3, 3, 9, 9, 3, level_cell::stone);
            }

            // Briarbill leaps over ponds that the hero has to go round.
            void arena_marsh(const pen& p, random_t& r)
            {
                octagon(p, 0, 0, 12, 12, 0, r.chance(50) ? level_cell::water : level_cell::border);
                octagon(p, 0, 0, 12, 12, r.between(3, 4), level_cell::ground);
                int a = r.between(2, 3), b = r.between(8, 9);
                p.rect(a, b, a + 1, b + r.below(2), level_cell::water);
                a = r.between(8, 9);
                b = r.between(2, 3);
                p.rect(a, b, a + r.below(2), b + 1, level_cell::water);
                if(r.chance(60)) p.rect(2, 6, 3, 6, level_cell::water);
                if(r.chance(60)) p.rect(9, 6, 10, 6, level_cell::water);
                octagon(p, 5, 5, 7, 7, r.below(2), level_cell::stone);
            }

            // The Sunstone Warden fires in fans: broken walls to hide behind.
            void arena_desert(const pen& p, random_t& r)
            {
                octagon(p, 0, 0, 12, 12, r.between(2, 3), level_cell::ground);
                octagon(p, 3, 3, 9, 9, r.between(1, 2), level_cell::stone);
                int near = r.between(2, 3), far_side = 12 - near;
                if(r.chance(50))
                {
                    p.cell(near, 6) = p.cell(far_side, 6) = level_cell::border;
                    p.cell(6, near) = p.cell(6, far_side) = level_cell::border;
                }
                else
                {
                    p.cell(near, 9) = p.cell(9, near) = level_cell::border;
                    p.cell(near, 4) = p.cell(4, near) = level_cell::border;
                    p.cell(far_side, 8) = p.cell(8, far_side) = level_cell::border;
                }
            }

            // An island over the underground river.
            void arena_cavern(const pen& p, random_t& r)
            {
                octagon(p, 0, 0, 12, 12, 0, level_cell::water);
                int a0 = r.below(2), a1 = 12 - r.below(2), b0 = r.below(2), b1 = 12 - r.below(2);
                octagon(p, a0, b0, a1, b1, r.between(3, 4), level_cell::ground);
                octagon(p, 4, 4, 8, 8, r.between(1, 2), level_cell::stone);
            }

            // Crevasses run in from the sides: a dash hops from one snowfield to the next.
            void arena_frost(const pen& p, random_t& r)
            {
                octagon(p, 0, 0, 12, 12, r.between(2, 3), level_cell::ground);
                octagon(p, 4, 4, 8, 8, r.between(1, 2), level_cell::stone);
                int skip = r.below(6);          // sometimes one is missing
                if(skip != 0) p.rect(0, 6, r.between(2, 3), 6, level_cell::water);
                if(skip != 1) p.rect(12 - r.between(2, 3), 6, 12, 6, level_cell::water);
                if(skip != 2) p.rect(6, 0, 6, r.between(2, 3), level_cell::water);
                if(skip != 3) p.rect(6, 12 - r.between(2, 3), 6, 12, level_cell::water);
            }

            // The Warden's court, with a broken ring of lava around it.
            void arena_ember(const pen& p, random_t& r)
            {
                octagon(p, 0, 0, 12, 12, r.between(2, 3), level_cell::ground);
                p.rect(3, 3, 9, 9, level_cell::water);
                p.rect(4, 4, 8, 8, level_cell::stone);
                if(r.chance(50))
                {
                    // Ways in on the four sides.
                    p.rect(3, 5, 9, 7, level_cell::stone);
                    p.rect(5, 3, 7, 9, level_cell::stone);
                }
                else
                {
                    // Ways in at the corners.
                    for(int i = 0; i < 4; ++i)
                    {
                        int a = i & 1 ? 8 : 3, b = i & 2 ? 8 : 3;
                        p.rect(a, b, a + 1, b + 1, level_cell::stone);
                    }
                }
            }

            // Thornhide's first charge must fall short of a hero who stands still
            // (115 units), so there's a way in at the bottom, 180 from the middle.
            void open_entrance()
            {
                for(int v = 13; v <= 15; ++v)
                {
                    for(int u = 13; u <= 15; ++u) plan.grid[v * size + u] = level_cell::ground;
                }
            }

            void draw_arena(level_biome biome, const pen& p, random_t& r)
            {
                switch(biome)
                {
                case level_biome::forest:   arena_forest(p, r); break;
                case level_biome::marsh:    arena_marsh(p, r); break;
                case level_biome::desert:   arena_desert(p, r); break;
                case level_biome::cavern:   arena_cavern(p, r); break;
                case level_biome::frost:    arena_frost(p, r); break;
                default:                    arena_ember(p, r); break;
                }
            }

            // -------------------------------------------------------- dressing

            int count_sides(int u, int v, level_cell c)
            {
                int n = 0;
                for(int s = 0; s < 4; ++s) n += at(u + side_u[s], v + side_v[s]) == c;
                return n;
            }

            // Knocks off corners and pushes the tree line back here and there,
            // so rooms don't look like they were drawn with a ruler.
            void roughen(random_t& r)
            {
                for(int v = first - 1; v <= first + side; ++v)
                {
                    for(int u = first - 1; u <= first + side; ++u)
                    {
                        level_cell& c = plan.grid[v * size + u];
                        if(c == level_cell::ground && count_sides(u, v, level_cell::border) == 2 && r.chance(45))
                        {
                            c = level_cell::border;
                        }
                        else if(c == level_cell::border && count_sides(u, v, level_cell::ground) == 1 &&
                                count_sides(u, v, level_cell::border) == 3 && r.chance(14))
                        {
                            c = level_cell::ground;
                        }
                    }
                }
            }

            // A patch of old paving where there's plenty of grass.
            void pave(random_t& r)
            {
                for(int tries = 0; tries < 6; ++tries)
                {
                    int u = r.between(first + 1, first + side - 2), v = r.between(first + 1, first + side - 2);
                    bool grass = true;
                    for(int i = 0; i < 9 && grass; ++i)
                    {
                        grass = at(u - 1 + i % 3, v - 1 + i / 3) == level_cell::ground;
                    }
                    if(! grass) continue;
                    for(int i = 0; i < 9; ++i) plan.grid[(v - 1 + i / 3) * size + u - 1 + i % 3] = level_cell::stone;
                    return;
                }
            }

            // Returns false if the plan is no good and another should be drawn.
            bool furnish(random_t& r)
            {
                int total = 0, any = -1;
                for(int c = 0; c < cells; ++c)
                {
                    if(is_floor(plan.grid[c]))
                    {
                        ++total;
                        if(any < 0 && open_all_round(c % size, c / size)) any = c;
                    }
                }
                level_probe.floor_cells = total;
                if(any < 0) return false;
                level_probe.unreachable = total - flood(any);
                if(level_probe.unreachable) return false;

                // The open cell nearest the centre.
                int best = 1 << 20;
                for(int c = 0; c < cells; ++c)
                {
                    int du = 2 * (c % size) - size, dv = 2 * (c / size) - size;
                    if(plan.layout != level_layout::arena) ++du, ++dv;
                    if(du * du + dv * dv < best && open_all_round(c % size, c / size))
                    {
                        best = du * du + dv * dv;
                        plan.middle = uint16_t(c);
                    }
                }

                // The hero starts at one end of the longest walk and the way
                // out is at the other.
                auto farthest = [&](int from)
                {
                    int n = flood(from);
                    while(--n > 0 && ! open_all_round(queue[n] % size, queue[n] / size)) { }
                    return int(queue[n]);
                };
                int one, two;
                if(plan.layout == level_layout::arena)
                {
                    // The boss waits in the middle; the hero comes in at the
                    // bottom of the screen and the way out is at the top.
                    if(best) return false;
                    int low = -1000, high = -1000;
                    one = two = any;
                    for(int c = 0; c < cells; ++c)
                    {
                        int u = c % size, v = c / size, aside = bn::abs(u - v);
                        if(! open_all_round(u, v)) continue;
                        if(u + v - aside > low) low = u + v - aside, one = c;
                        if(-u - v - aside > high) high = -u - v - aside, two = c;
                    }
                    flood(one);
                    if(dist[plan.middle] < 5) return false;
                }
                else
                {
                    one = farthest(any);
                    two = farthest(one);
                }
                if(dist[two] < 6) return false;
                plan.hero = uint16_t(one);
                plan.exit = uint16_t(two);
                level_probe.route = dist[two];

                // A worn trail between them, then the odd half-buried stone.
                int at_cell = two;
                while(at_cell != one)
                {
                    if(plan.grid[at_cell] == level_cell::ground) plan.grid[at_cell] = level_cell::path;
                    int next = at_cell;
                    for(int s = 0; s < 4; ++s)
                    {
                        int u = at_cell % size + side_u[s], v = at_cell / size + side_v[s];
                        if(! inside(u, v)) continue;
                        int n = v * size + u;
                        // Both ways round are as short: an arena's trail goes up the middle.
                        if(dist[n] < dist[next] || (plan.layout == level_layout::arena && dist[n] == dist[next] && next != at_cell &&
                                                    bn::abs(u - v) < bn::abs(next % size - next / size)))
                        {
                            next = n;
                        }
                    }
                    at_cell = next;
                }
                for(level_cell& c : plan.grid)
                {
                    if(c == level_cell::ground && r.chance(6)) c = level_cell::mossy;
                }
                return true;
            }

            void draw_plan(level_biome biome, level_layout layout, random_t& r)
            {
                for(level_cell& c : plan.grid) c = level_cell::border;
                pen p = { r.chance(50), r.chance(50), r.chance(50) };
                switch(layout)
                {
                case level_layout::bend:        draw_bend(p, r); break;
                case level_layout::hall:        draw_hall(p, r); break;
                case level_layout::courtyard:   draw_courtyard(p, r); break;
                case level_layout::islands:     draw_islands(p, r); break;
                case level_layout::crossroads:  draw_crossroads(p, r); break;
                case level_layout::switchback:  draw_switchback(p, r); break;
                case level_layout::lake:        draw_lake(p, r); break;
                case level_layout::gorge:       draw_gorge(p, r); break;
                case level_layout::arena:
                    p.across = arena_side;
                    draw_arena(biome, p, r);
                    break;
                default:                        p.rect(0, 0, 11, 11, level_cell::ground); break;
                }
            }

            // -------------------------------------------------------- picture
            //
            // Pieces are stacked cell by cell, back to front (dof_level_paint.h).

            constexpr int map_cols = map_w / 8, map_rows = map_h / 8;
            constexpr int max_tiles = 860;          // leaves room for the water, the weather and the text

            BN_DATA_EWRAM_BSS alignas(int) uint16_t map[map_cols * map_rows];    // refs, then map cells
            BN_DATA_EWRAM_BSS uint32_t nodes[cell_stack::max_nodes];
            BN_DATA_EWRAM_BSS uint16_t hash[cell_stack::hash_size];
            BN_DATA_EWRAM_BSS uint16_t used[max_tiles];                          // id drawn in each tile
            cell_stack cells_on_map;
            int tile_count = 0;

            void stamp(kit_piece piece, int u, int v, bool mirrored)
            {
                const tilekit::piece& p = kit->pieces[int(piece)];
                int col = (map_w / 2 + (u - v) * 32 - 32) / 8 + (mirrored ? 8 - p.x - p.w : p.x);
                int row = (map_h / 2 + (u + v - size) * 16) / 8 + p.y;
                int top = bn::max(0, -row), bottom = bn::min(int(p.h), map_rows - row);
                int left = bn::max(0, -col), right = bn::min(int(p.w), map_cols - col);
                if(top >= bottom || left >= right) return;
                const uint16_t* refs = kit->refs + p.first + top * p.w + (mirrored ? p.w - 1 - left : left);
                stack_cells(cells_on_map, refs, p.w, mirrored ? -1 : 1, mirrored,
                            map + (row + top) * map_cols + col + left, map_cols, right - left, bottom - top);
            }

            unsigned speckle(int u, int v)
            {
                unsigned h = unsigned(u + 64) * 73856093u ^ unsigned(v + 64) * 19349663u;
                return (h ^ (h >> 13)) >> 3;
            }

            bool is_land(level_cell c)
            {
                return c != level_cell::water && ! is_bridge(c);
            }

            void stamp_ground(int u, int v, int thrift)
            {
                level_cell c = at(u, v);
                if(c == level_cell::border)
                {
                    stamp(kit_piece::border, u, v, false);
                    return;
                }

                if(! is_land(c))
                {
                    if(! kit->gorge) stamp(kit_piece::deep, u, v, false);
                    // Banks lie in the water, along whichever sides have land.
                    bool land[4];
                    for(int s = 0; s < 4; ++s) land[s] = is_land(at(u + side_u[s], v + side_v[s]));
                    if(kit->gorge) { }      // cliffs, already there
                    else if(land[0] && land[1]) stamp(kit_piece::bank_n, u, v, false);
                    else if(land[0]) stamp(kit_piece::bank_nw, u, v, false);
                    else if(land[1]) stamp(kit_piece::bank_nw, u, v, true);
                    // In a channel one cell wide the near bank is out of sight, or no water would show.
                    bool near_right = land[2] && (kit->gorge || ! land[0]), near_left = land[3] && (kit->gorge || ! land[1]);
                    if(near_right && near_left) stamp(kit_piece::bank_s, u, v, false);
                    else if(near_right) stamp(kit_piece::bank_se, u, v, false);
                    else if(near_left) stamp(kit_piece::bank_se, u, v, true);
                    return;
                }

                if(c == level_cell::stone)
                {
                    bool edge[4];
                    for(int s = 0; s < 4; ++s)
                    {
                        level_cell n = at(u + side_u[s], v + side_v[s]);
                        edge[s] = n != level_cell::stone && ! is_bridge(n);
                    }
                    if(edge[0] && edge[1]) stamp(kit_piece::stone_n, u, v, false);
                    else if(edge[2] && edge[3]) stamp(kit_piece::stone_s, u, v, false);
                    else if(edge[0] && edge[3]) stamp(kit_piece::stone_w, u, v, false);
                    else if(edge[1] && edge[2]) stamp(kit_piece::stone_w, u, v, true);
                    else if(edge[0]) stamp(kit_piece::stone_nw, u, v, false);
                    else if(edge[1]) stamp(kit_piece::stone_nw, u, v, true);
                    else if(edge[2]) stamp(kit_piece::stone_se, u, v, false);
                    else if(edge[3]) stamp(kit_piece::stone_se, u, v, true);
                    else stamp(kit_piece::stone, u, v, false);
                    return;
                }

                // Flowers and bare patches only where plain grass is all round,
                // so each costs its own tiles and no mixtures.
                unsigned h = speckle(u, v);
                bool special = c == level_cell::ground && (thrift < 2 || kit->gorge) && (u & 1) && (v & 1) && h % 3;
                for(int i = 0; i < 9 && special; ++i)
                {
                    special = at(u - 1 + i % 3, v - 1 + i / 3) == level_cell::ground;
                }
                stamp(special ? kit_piece(int(kit_piece::ground0) + h % 3) : kit_piece::ground0, u, v, false);
                if(c == level_cell::path) stamp(kit_piece::path, u, v, false);
                if(c == level_cell::mossy) stamp(kit_piece::mossy, u, v, false);
            }

            // Hangs the far walls of a gorge, a few cells deep. Nearer ground is
            // drawn over them afterwards.
            void stamp_cliffs(int u, int v, int thrift)
            {
                if(is_land(at(u, v))) return;
                // Neighbours take neighbouring slices, so the rock runs on. The same
                // slice over and over saves about 300 tiles when a room needs it.
                auto slice = [&](int along) { return kit_piece(int(kit_piece::cliff0) + (thrift == 2 ? 0 : unsigned(along) % 3)); };
                if(is_land(at(u - 1, v))) stamp(slice(60 - v), u, v, false);
                if(is_land(at(u, v - 1))) stamp(slice(60 - u), u, v, true);
            }

            // One arch from bank to bank, however many cells the bridge has.
            void stamp_bridge_side(int u, int v)
            {
                level_cell c = at(u, v);
                if(! is_bridge(c)) return;
                bool along_u = c == level_cell::bridge_u;
                bool far_end = is_land(along_u ? at(u - 1, v) : at(u, v - 1));
                bool near_end = is_land(along_u ? at(u + 1, v) : at(u, v + 1));
                stamp(kit_piece::bridge_side, u, v, along_u);
                if(far_end) stamp(kit_piece::arch_far, u, v, along_u);
                if(near_end) stamp(kit_piece::arch_near, u, v, along_u);
            }

            // The middle of the paving, when it's wide enough to frame an emblem.
            void stamp_emblem()
            {
                int n = 0, su = 0, sv = 0;
                for(int i = 0; i < size * size; ++i)
                {
                    if(plan.grid[i] == level_cell::stone) { ++n; su += i % size; sv += i / size; }
                }
                int best = -1, nearest = 1 << 30;
                for(int i = 0; i < size * size; ++i)
                {
                    int u = i % size, v = i / size;
                    bool framed = true;
                    for(int k = 0; k < 9 && framed; ++k) framed = at(u - 1 + k % 3, v - 1 + k / 3) == level_cell::stone;
                    int du = u * n - su, dv = v * n - sv, d = du * du + dv * dv;
                    if(framed && d < nearest) { best = i; nearest = d; }
                }
                if(best >= 0) stamp(kit_piece::emblem, best % size, best / size, false);
            }

            // How many cells straight up the screen are clear of the play area.
            int headroom(int u, int v)
            {
                for(int k = 0; k < 5; ++k)
                {
                    if(at(u - k - 1, v - k) != level_cell::border || at(u - k, v - k - 1) != level_cell::border ||
                       at(u - k - 1, v - k - 1) != level_cell::border)
                    {
                        return k;
                    }
                }
                return 5;
            }

            bool near_play(int u, int v)
            {
                for(int dv = -3; dv <= 3; ++dv)
                {
                    for(int du = -3; du <= 3; ++du)
                    {
                        if(at(u + du, v + dv) != level_cell::border) return true;
                    }
                }
                return false;
            }

            void stamp_tree(int u, int v, int thrift)
            {
                if(at(u, v) != level_cell::border || ! near_play(u, v)) return;
                // Each room has two kinds of tree in a tight pattern, so where
                // they overlap repeats too and shares tiles.
                int room = headroom(u, v);
                if(kit->walls)
                {
                    // Steps of rock, rising away from the floor, with a few pillars.
                    if(room < 2)
                    {
                        stamp(kit_piece::bush, u, v, false);
                        return;
                    }
                    bool high = room >= 3 && ! thrift && plan.trees && (((u >> 1) + (v >> 1)) & 1);
                    stamp(high ? kit_piece::tall0 : kit_piece::tall1, u, v, false);
                    if(! high && room >= 5 && thrift < 2 && u % 3 == 1 && v % 3 == 1) stamp(kit_piece::tall2, u, v, false);
                    return;
                }
                int mix = thrift ? 0 : plan.trees;
                bool odd = (u + v) & 1;
                if(room < 2) stamp(kit_piece::bush, u, v, false);
                else if(room >= 4 && mix && (mix == 1 ? odd : ! odd)) stamp(kit_piece::tall2, u, v, false);
                else if(room >= 3 && mix > 1 && odd) stamp(kit_piece::tall0, u, v, false);
                else stamp(kit_piece::tall1, u, v, false);

                // Undergrowth between the trunks, so the far edge of the grass isn't a ruled line.
                if(room >= 2 && ((at(u + 1, v) != level_cell::border && (v & 1)) ||
                                 (at(u, v + 1) != level_cell::border && (u & 1))))
                {
                    stamp(kit_piece::bush, u, v, false);
                }
            }

            // How deep among the trees each 8x8 cell is, 0 to 3, by growing the
            // open area outward a few cells at a time: a row is 128 bits.
            struct bits
            {
                uint32_t w[map_cols / 32];

                bits operator|(const bits& o) const
                {
                    return { { w[0] | o.w[0], w[1] | o.w[1], w[2] | o.w[2], w[3] | o.w[3] } };
                }

                bits operator&(const bits& o) const
                {
                    return { { w[0] & o.w[0], w[1] & o.w[1], w[2] & o.w[2], w[3] & o.w[3] } };
                }

                bits right(int n) const         // toward higher columns
                {
                    int m = 32 - n;
                    return { { w[0] << n, w[1] << n | w[0] >> m, w[2] << n | w[1] >> m, w[3] << n | w[2] >> m } };
                }

                bits left(int n) const
                {
                    int m = 32 - n;
                    return { { w[0] >> n | w[1] << m, w[1] >> n | w[2] << m, w[2] >> n | w[3] << m, w[3] >> n } };
                }

                int get(int col) const { return w[col >> 5] >> (col & 31) & 1; }
            };

            BN_DATA_EWRAM_BSS bits open_rows[map_rows];

            void find_open()
            {
                for(int row = 0; row < map_rows; ++row)
                {
                    bits b = {};
                    int sum = (row * 8 + 4 - map_h / 2 + size * 16) * 2;
                    for(int col = 0; col < map_cols; ++col)
                    {
                        int diff = col * 8 + 4 - map_w / 2;
                        // 32 (u + v) and 32 (u - v) from the screen position.
                        if(at((sum + diff) >> 6, (sum - diff) >> 6) != level_cell::border) b.w[col >> 5] |= 1u << (col & 31);
                    }
                    open_rows[row] = b;
                }
            }

            void shade_row(int row)
            {
                auto open = [&](int r) { return unsigned(r) < unsigned(map_rows) ? open_rows[r] : bits(); };
                bits here = open(row), up = open(row - 2), down = open(row + 2);
                bits bright = here & here.left(3) & here.right(3) & up & down;
                bits close = here | here.left(3) | here.right(3) | up | down;
                bits high = open(row - 3), low = open(row + 3);
                bits dim = here.left(7) | here.right(7) | open(row - 5) | open(row + 5) |
                           high.left(5) | high.right(5) | low.left(5) | low.right(5);
                uint16_t* out = map + row * map_cols;
                for(int col = 0; col < map_cols; ++col)
                {
                    int shade = bright.get(col) ? 0 : close.get(col) ? 1 : dim.get(col) ? 2 : 3;
                    out[col] = uint16_t(hash[out[col] >> 1] | (out[col] & 1) << 10 | shade << 12);
                }
            }

            // Works the whole picture out. False if it needs too many tiles.
            bool paint(int thrift)
            {
                bn::memory::clear(map);
                bn::memory::clear(hash);
                cells_on_map = { kit->tiles, kit->solid, kit->tile_count, nodes, hash, 0, false };

                // Diamonds beyond the grid fill the corners of the map with woods.
                auto each = [&](auto&& draw)
                {
                    for(int s = 3; s <= 2 * size - 3; ++s)
                    {
                        for(int d = -17; d <= 17; ++d)
                        {
                            if(((s + d) & 1) == 0) draw((s + d) >> 1, (s - d) >> 1);
                        }
                    }
                };
                if(kit->gorge)
                {
                    each([&](int u, int v) { if(! is_land(at(u, v))) stamp(kit_piece::deep, u, v, false); });
                    each([&](int u, int v) { stamp_cliffs(u, v, thrift); });
                }
                else each([&](int u, int v) { if(! is_land(at(u, v))) stamp_ground(u, v, thrift); });
                each([&](int u, int v) { stamp_bridge_side(u, v); });
                each([&](int u, int v) { if(kit->gorge || is_land(at(u, v))) stamp_ground(u, v, thrift); });
                stamp_emblem();
                each([&](int u, int v)
                {
                    level_cell c = at(u, v);
                    if(is_bridge(c))
                    {
                        stamp(kit_piece::bridge, u, v, c == level_cell::bridge_u);
                        stamp(kit_piece::rail, u, v, c == level_cell::bridge_u);
                    }
                });
                each([&](int u, int v) { stamp_tree(u, v, thrift); });
                level_probe.nodes = cells_on_map.node_count;

                // Hand out tiles in order of appearance. The hash table's work
                // is done, so it holds each id's tile now.
                bn::memory::clear(hash);
                tile_count = 1;
                used[0] = 0;
                bool fits = ! cells_on_map.full;
                for(int i = 0; i < map_cols * map_rows; ++i)
                {
                    int id = map[i] >> 1;
                    if(id && ! hash[id])
                    {
                        if(tile_count < max_tiles)
                        {
                            used[tile_count] = uint16_t(id);
                            hash[id] = uint16_t(tile_count);
                        }
                        else
                        {
                            fits = false;
                            // Out of looks to drop: borrow a tile so the room
                            // still works, with a few wrong-looking cells.
                            if(thrift == 2)
                            {
                                hash[id] = 1;
                                continue;
                            }
                        }
                        ++tile_count;
                    }
                }
                level_probe.tiles = tile_count;
                level_probe.wanted[thrift] = tile_count;
                if(! fits && thrift < 2) return false;

                find_open();
                for(int row = 0; row < map_rows; ++row) shade_row(row);
                return true;
            }

        }

        // ---------------------------------------------------------- the level

        namespace
        {
            // Cells with only plain floor on them and all round: nothing in the
            // level can push a body there, and most of a fight happens on them.
            BN_DATA_EWRAM_BSS bool open_floor[cells];

            void mark_open()
            {
                for(int c = 0; c < cells; ++c)
                {
                    bool open = is_floor(plan.grid[c]) && ! is_bridge(plan.grid[c]);
                    for(int i = 0; i < 9 && open; ++i)
                    {
                        open = is_floor(at(c % size + i % 3 - 1, c / size + i / 3 - 1));
                    }
                    open_floor[c] = open;
                }
            }
        }

        void generate(level_biome biome, level_layout layout, unsigned seed)
        {
            static constexpr const tilekit* kits[int(level_biome::count)] = {
                &forest_tilekit, &marsh_tilekit, &desert_tilekit, &cavern_tilekit, &frost_tilekit, &ember_tilekit,
            };
            kit = kits[int(biome)];
            level_probe.biome = int(biome);
            plan.layout = layout;
            level_probe.layout = int(layout);
            level_probe.seed = int(seed);
            level_probe.tries = 0;
            random_t r = { seed * 2654435761u ^ (unsigned(layout) + 1) * 0x9E3779B1u };
            if(! r.state) r.state = 1;

            constexpr int max_tries = 12;
            for(; level_probe.tries < max_tries; ++level_probe.tries)
            {
                draw_plan(biome, layout, r);
                if(level_probe.tries < 8) roughen(r);
                if(layout == level_layout::arena)
                {
                    if(biome == level_biome::forest) open_entrance();
                }
                else if(r.chance(60)) pave(r);
                if(furnish(r)) break;
            }
            if(level_probe.tries == max_tries)
            {
                ++level_probe.failed;
                plan.layout = level_layout::clearing;
                draw_plan(biome, level_layout::clearing, r);
                furnish(r);
            }
            plan.trees = uint8_t(r.below(3));
            level_probe.hero_cell = plan.hero;
            level_probe.exit_cell = plan.exit;

            level_probe.thrift = 0;
            while(! paint(level_probe.thrift) && level_probe.thrift < 2) ++level_probe.thrift;
            mark_open();
        }

        level_layout layout()
        {
            return plan.layout;
        }

        bool wooden_bridges()
        {
            return kit->wooden;
        }

        bn::string_view name(level_biome biome, level_layout layout)
        {
            static constexpr bn::string_view names[int(level_biome::count)][int(level_layout::count)] = {
                { "Crooked Path", "Twin Clearings", "Moated Court", "Stepping Isles", "Old Crossroads", "Winding Trail", "Mirror Lake", "Old Causeways" },
                { "Rotting Bend", "Twin Hollows", "Drowned Court", "Bogwater Isles", "Mire Crossing", "Sinking Trail", "Blackwater Pool", "Drowned Road" },
                { "Broken Colonnade", "Twin Terraces", "Sunken Court", "Canyon Mesas", "Sunstone Cross", "Dry Gulch", "The Sinkhole", "Sunspire Gorge" },
                { "Hollow Elbow", "Twin Grottos", "Rune Court", "Underground Isles", "Delver's Cross", "Winding Galleries", "Glimmer Pool", "The Long Drop" },
                { "Snowbound Bend", "Twin Snowfields", "Frozen Court", "Drifting Floes", "Winter Cross", "Icebound Trail", "Glacier Eye", "Broken Pass" },
                { "Scorched Bend", "Twin Forges", "Molten Court", "Cinder Isles", "Ashen Cross", "Slag Trail", "Magma Heart", "Burning Divide" },
            };
            static constexpr bn::string_view arenas[int(level_biome::count)] = {
                "Grove Ring", "Bog Hollow", "Sunspire Ring", "Crystal Abyss", "Glacial Crown", "Sanctum Ring",
            };
            return layout < level_layout::count ? names[int(biome)][int(layout)] : arenas[int(biome)];
        }

        bn::string_view short_name(level_biome biome, level_layout layout)
        {
            static constexpr bn::string_view arenas[int(level_biome::count)] = {
                "Grove", "Hollow", "SunRing", "Abyss", "Crown", "Sanctum",
            };
            switch(layout)
            {
            case level_layout::bend:        return "Path";
            case level_layout::hall:        return "Twins";
            case level_layout::courtyard:   return "Court";
            case level_layout::islands:     return "Isles";
            case level_layout::crossroads:  return "Cross";
            case level_layout::switchback:  return "Trail";
            case level_layout::lake:        return "Lake";
            case level_layout::gorge:       return "Gorge";
            case level_layout::arena:       return arenas[int(biome)];
            default:                        return "Glade";
            }
        }

        level_cell at(int u, int v)
        {
            return inside(u, v) ? plan.grid[v * size + u] : level_cell::border;
        }

        // The diamond at (0, 0) has its top corner at world (-328, -328), which
        // is where a 64x32 px cell lands on the map's 8 px grid.
        level_cell at(const bn::fixed_point& world)
        {
            return at((world.x().floor_integer() + 328) >> 5, (world.y().floor_integer() + 328) >> 5);
        }

        bool walkable(int u, int v)
        {
            return is_floor(at(u, v));
        }

        bn::fixed_point centre(int cell)
        {
            return bn::fixed_point(cell % size * cell_units - 312, cell / size * cell_units - 312);
        }

        bn::fixed_point hero_spot() { return centre(plan.hero); }
        bn::fixed_point exit_spot() { return centre(plan.exit); }
        bn::fixed_point middle_spot() { return centre(plan.middle); }

        int open_spots(bn::fixed_point* out, int max_count, unsigned seed, int* tried)
        {
            int count = 0;
            int i = tried ? *tried : 0;         // carry on after the last batch
            int c = int((seed % cells + i * 147) % cells);
            for(; i < cells && count < max_count; ++i)
            {
                c = (c + 147) % cells;          // no factor in common with 400: visits every cell
                if(plan.grid[c] != level_cell::path && c != plan.hero && c != plan.exit &&
                   open_all_round(c % size, c / size))
                {
                    out[count++] = centre(c);
                }
            }
            if(tried) *tried = i;
            return count;
        }

        bn::fixed_point push_out(bn::fixed_point p, int radius, bool over_water)
        {
            auto blocked = [&](int u, int v)
            {
                level_cell c = at(u, v);
                return c == level_cell::border || (c == level_cell::water && ! over_water);
            };

            // Two passes settle corners, where two cells push at once.
            for(int pass = 0; pass < 2; ++pass)
            {
                int cu = (p.x().floor_integer() + 328) >> 5, cv = (p.y().floor_integer() + 328) >> 5;

                if(inside(cu, cv) && open_floor[cv * size + cu]) return p;
                if(blocked(cu, cv))
                {
                    // A little way in: back out through the nearest open side.
                    bn::fixed best = radius;
                    int out = -1;
                    for(int s = 0; s < 4; ++s)
                    {
                        if(blocked(cu + side_u[s], cv + side_v[s])) continue;
                        bn::fixed in = side_u[s] < 0 ? p.x() - (cu * 32 - 328) : side_u[s] > 0 ? (cu * 32 - 296) - p.x() :
                                       side_v[s] < 0 ? p.y() - (cv * 32 - 328) : (cv * 32 - 296) - p.y();
                        if(in < best)
                        {
                            best = in;
                            out = s;
                        }
                    }
                    if(out < 0) return p;
                    p += bn::fixed_point(side_u[out] * (best + radius), side_v[out] * (best + radius));
                    continue;
                }

                for(int s = 0; s < 4; ++s)
                {
                    if(! blocked(cu + side_u[s], cv + side_v[s])) continue;
                    if(side_u[s] < 0) p.set_x(bn::max(p.x(), bn::fixed(cu * 32 - 328 + radius)));
                    if(side_u[s] > 0) p.set_x(bn::min(p.x(), bn::fixed(cu * 32 - 296 - radius)));
                    if(side_v[s] < 0) p.set_y(bn::max(p.y(), bn::fixed(cv * 32 - 328 + radius)));
                    if(side_v[s] > 0) p.set_y(bn::min(p.y(), bn::fixed(cv * 32 - 296 - radius)));
                }
                level_cell here = at(cu, cv);
                if(is_bridge(here) && ! over_water && ! kit->wooden && ! pass)
                {
                    // These are narrower than their cell: ease walkers off the parapet.
                    bn::fixed across = here == level_cell::bridge_u ? p.y() - (cv * 32 - 312) : p.x() - (cu * 32 - 312);
                    bn::fixed ease = bn::clamp(bn::clamp(across, bn::fixed(-4), bn::fixed(4)) - across, bn::fixed(-1), bn::fixed(1));
                    if(here == level_cell::bridge_u) p.set_y(p.y() + ease);
                    else p.set_x(p.x() + ease);
                }
                for(int i = 0; i < 4; ++i)
                {
                    int du = i & 1 ? 1 : -1, dv = i & 2 ? 1 : -1;
                    if(! blocked(cu + du, cv + dv)) continue;
                    bn::fixed dx = p.x() - (cu * 32 - 328 + (du > 0 ? 32 : 0));
                    bn::fixed dy = p.y() - (cv * 32 - 328 + (dv > 0 ? 32 : 0));
                    bn::fixed d2 = dx * dx + dy * dy;
                    if(d2 >= radius * radius || d2 <= 0) continue;
                    bn::fixed d = bn::sqrt(d2);
                    if(d <= 0) continue;
                    bn::fixed push = (radius - d) / d;
                    p += bn::fixed_point(dx * push, dy * push);
                }
            }
            return p;
        }

        namespace
        {
            // Room for a body to walk straight from one point to another.
            bool clear_line(const bn::fixed_point& from, const bn::fixed_point& to)
            {
                bn::fixed dx = to.x() - from.x(), dy = to.y() - from.y();
                bn::fixed longest = bn::max(bn::abs(dx), bn::abs(dy));
                int steps = longest.round_integer() / 10 + 1;
                if(steps > 26) return false;
                // Two rays, one down each side.
                bn::fixed ox = longest > 0 ? dy / longest * 8 : bn::fixed(0);
                bn::fixed oy = longest > 0 ? -dx / longest * 8 : bn::fixed(0);
                dx /= steps;
                dy /= steps;
                // Plain integers from here: every foe on foot comes through this loop.
                constexpr int origin = 328 << 12, to_cell = 12 + 5;
                int lx = (from.x() + ox).data() + origin, ly = (from.y() + oy).data() + origin;
                int rx = (from.x() - ox).data() + origin, ry = (from.y() - oy).data() + origin;
                int step_x = dx.data(), step_y = dy.data();
                for(int i = 1; i < steps; ++i)
                {
                    lx += step_x; ly += step_y; rx += step_x; ry += step_y;
                    int lu = lx >> to_cell, lv = ly >> to_cell, ru = rx >> to_cell, rv = ry >> to_cell;
                    if(! inside(lu, lv) || ! is_floor(plan.grid[lv * size + lu]) ||
                       ! inside(ru, rv) || ! is_floor(plan.grid[rv * size + ru]))
                    {
                        return false;
                    }
                }
                return true;
            }

            int cell_index(const bn::fixed_point& p)
            {
                int u = (p.x().floor_integer() + 328) >> 5, v = (p.y().floor_integer() + 328) >> 5;
                return inside(u, v) ? v * size + u : -1;
            }

            // Distances are kept while the hero stays in the same cell, and
            // while they're in the air over water. Otherwise update() works
            // out new ones; the old map serves for those few frames.
            void track(const bn::fixed_point& hero)
            {
                int c = cell_index(hero);
                if(c >= 0 && is_floor(plan.grid[c])) wanted_from = c;
            }
        }

        void update()
        {
            uint8_t* next = dist == dist_maps[0] ? dist_maps[1] : dist_maps[0];
            if(filling_from < 0)
            {
                if(wanted_from < 0 || wanted_from == dist_from) return;
                filling_from = wanted_from;
                bn::memory::set_bytes(far, cells, next);
                next[filling_from] = 0;
                queue[0] = uint16_t(filling_from);
                fill_at = 0;
                fill_count = 1;
            }

            // All at once this took up to half a frame. Floor never touches
            // the edge of the map, so the neighbours need no bounds check.
            constexpr int cells_a_frame = 32;
            constexpr int beside[4] = { -1, -size, 1, size };
            int stop = bn::min(fill_at + cells_a_frame, cells);
            for(; fill_at < fill_count && fill_at < stop; ++fill_at)
            {
                int c = queue[fill_at];
                uint8_t d = uint8_t(next[c] + 1);
                for(int step : beside)
                {
                    int n = c + step;
                    if(next[n] != far || ! is_floor(plan.grid[n])) continue;
                    next[n] = d;
                    queue[fill_count++] = uint16_t(n);
                }
            }
            if(fill_at == fill_count)
            {
                dist = next;
                dist_from = filling_from;
                filling_from = -1;
            }
        }

        bn::fixed_point steer(const bn::fixed_point& from, const bn::fixed_point& hero)
        {
            track(hero);
            int c = cell_index(from);
            if(c < 0 || dist[c] == far || dist[c] < 2 || clear_line(from, hero)) return hero;

            // Follow the route for as long as it can be cut straight to.
            bn::fixed_point goal = hero;
            for(int step = 0; step < 5 && dist[c]; ++step)
            {
                int next = c;
                for(int s = 0; s < 4; ++s)
                {
                    int u = c % size + side_u[s], v = c / size + side_v[s];
                    if(inside(u, v) && dist[v * size + u] < dist[next]) next = v * size + u;
                }
                if(step && ! clear_line(from, centre(next))) break;
                c = next;
                goal = centre(c);
            }
            return goal;
        }

        bn::fixed_point spawn_near(const bn::fixed_point& hero, unsigned random)
        {
            track(hero);
            int best = plan.exit;
            int pick = int(random % cells);
            for(int i = 0; i < cells; ++i)
            {
                pick = (pick + 147) % cells;
                level_cell c = plan.grid[pick];
                if(dist[pick] == far || is_bridge(c) || dist[pick] < 2 || dist[pick] > 6) continue;
                bn::fixed_point p = centre(pick);
                bn::fixed dx = p.x() - hero.x(), dy = p.y() - hero.y();
                bn::fixed d2 = dx * dx + dy * dy;
                if(d2 > 52 * 52 && d2 < 150 * 150)
                {
                    best = pick;
                    break;
                }
            }
            return centre(best) + bn::fixed_point(int(random >> 9) % 13 - 6, int(random >> 5) % 13 - 6);
        }

        bn::regular_bg_ptr create_bg()
        {
            bn::regular_bg_tiles_ptr tiles = bn::regular_bg_tiles_ptr::allocate(tile_count, bn::bpp_mode::BPP_4);
            bn::span<bn::tile> vram = *tiles.vram();
            for(int i = 0; i < tile_count; ++i) draw_cell(cells_on_map, used[i], vram[i]);
            level_probe.vram = int(vram.data());
            bn::bg_palette_ptr palette = bn::bg_palette_ptr::create(
                bn::bg_palette_item(bn::span<const bn::color>(kit->colors, 64), bn::bpp_mode::BPP_4));
            bn::regular_bg_map_item item(reinterpret_cast<const bn::regular_bg_map_cell&>(map[0]),
                                         bn::size(map_cols, map_rows));
            return bn::regular_bg_ptr::create(
                0, 0, bn::regular_bg_map_ptr::create(item, bn::move(tiles), bn::move(palette)));
        }
    }
}
