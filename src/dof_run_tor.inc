// Private descent methods. The physical axe alone collides; trails are decor.
        bool tor_hero() const {return _save.active_hero==tor_art::variant;}
        bool tor_spinning() const {return tor_hero() && _swing_stage==4 && _swing_tick>=0;}
        int tor_age() const {return _swing_tick-(_tor_late?5:0);}
        int tor_direction() const
        {
            constexpr int indices[]={0,1,2,3,4,4,5,6,7};
            return indices[(_attack_y+1)*3+_attack_x+1];
        }
        void clear_tor()
        {
            _tor_axe.reset();_tor_extras.clear();for(auto& sprite:_tor_trails)sprite.reset();_tor_fx.clear();
            _tor_late=false;_tor_extension=0;_tor_rest=0;_tor_paused=false;
            if(tor_hero()) {_swing_tick=-1;_swing_stage=0;_combo_stage=0;_attack_queued=false;}
            tor_art::probe.axe=0;tor_art::probe.trails=0;tor_art::probe.fx=0;
        }
        bn::fixed tor_range_scale(int age) const
        {
            if(age<0 || age>=28)return 1;
            bn::fixed envelope=bn::min(bn::fixed(1),bn::fixed(bn::min(age,27-age))/4);
            return 1+envelope*bn::min(_book.level(boon_id::wide_arc),2)/5;
        }
        bn::fixed_point tor_offset(int age) const
        {
            const int* row=tor_art::motion[_tor_direction][bn::clamp(age,0,38)];
            bn::fixed scale=tor_range_scale(age);
            return bn::fixed_point(row[0]*scale,row[1]*scale);
        }
        bn::fixed_point tor_axe_floor(int age) const
        {
            bn::fixed_point offset=tor_offset(age);
            return (age<28?_tor_origin:_pos)+bn::fixed_point(offset.y()+offset.x()/2,offset.y()-offset.x()/2);
        }
        void tor_begin_spin(bool late)
        {
            _swing_stage=4;_combo_stage=4;_swing_tick=0;_attack_queued=false;
            _tor_late=late;_tor_direction=tor_direction();_tor_paused=false;
            _tor_axe.reset();_tor_extras.clear();for(auto& sprite:_tor_trails)sprite.reset();
            ++_swing_id;++combo_probe.finishers;++tor_art::probe.finishers;
            if(late)++tor_art::probe.late_links;else ++tor_art::probe.early_links;
        }
        // extra: which of Sure Throw's extra axes hit, or -1 for the real one.
        bool tor_contact(enemy& e,bool spinning,const bn::fixed_point& from,int extra=-1)
        {
            if(extra>=0) {if(!first_extra_hit(e,_swing_id,extra))return false;}
            else if(e.last_swing==_swing_id) {if(spinning)++tor_art::probe.duplicates;return false;}
            else e.last_swing=_swing_id;
            if(block_knight(e,from,spinning)) {++tor_art::probe.armor_blocks;return false;}
            bool heavy=_swing_stage==3;
            int damage=spinning?_damage*2:heavy?_damage+(_damage+1)/2:_damage;
            e.hp-=hero_hit(damage,_gear[gear_stat::damage]+(spinning?_gear[gear_stat::knife]:0),extra>=0);e.flash=6;
            if(extra>=0) {++extra_probe.hits;extra_probe.last_damage=_last_hit_damage;}
            tor_art::probe.last_damage=_last_hit_damage;
            if(spinning) {++tor_art::probe.spin_hits;++combo_probe.hits;}
            else ++tor_art::probe.normal_hits;
            ++combat_probe.hits;
            strike_feedback(e,spinning?impact_beat::spin:heavy?impact_beat::heavy:impact_beat::normal,
                            _swing_id,extra>=0?6+extra:spinning?5:0,!spinning || !_tor_paused);
            if(spinning)_tor_paused=true;
            if(!is_boss(e.kind))e.knock=from_angle(angle_between(_pos,e.pos),spinning?4:heavy?5:3);
            on_strike_hit(e);trigger_stormcall(e.pos,nullptr);
            bn::sound_items::sfx_hit.play_optional(spinning?0.65:0.55,heavy?0.85:1,0);
            return true;
        }
        void tor_normal_hits()
        {
            int active=_swing_stage==3?5:4;
            if(_swing_tick<active || _swing_tick>=9)return;
            bn::fixed scale=1+bn::fixed(bn::min(_book.level(boon_id::wide_arc),2))/5;
            int reach=((_swing_stage==3?29:25)*scale).round_integer();
            int width=(20*scale).round_integer();
            bn::fixed x=_attack_x,y=_attack_y;
            if(_attack_x && _attack_y){x*=bn::fixed(.7071);y*=bn::fixed(.7071);}
            auto contains=[&](const bn::fixed_point& at,int r)
            {
                bn::fixed_point delta=project(at)-project(_pos);bn::fixed dx=delta.x(),dy=delta.y()*2;
                return combat_art::contains((dx*x+dy*y).round_integer(),(-dx*y+dy*x).round_integer(),r,reach,width);
            };
            for(enemy& e:_enemies)
                if(e.hp>0 && e.spawn==0 && contains(e.pos,radius(e.kind)))tor_contact(e,false,_pos);
            for(auto& prop:_destructibles)if(prop.state==0 && contains(prop.pos,10))shatter_destructible(prop);
            for(auto& prop:_props)if(!prop.destroyed && (prop.hp>0 || prop.is_rune_switch) && contains(prop.pos,prop_radius))hit_arena_prop(prop);
            if(_chest && _chest->state==1 && contains(_chest->pos,14))open_chest();
        }
        // Extra axe n's place: the real one's, turned about the circle's middle,
        // half way round for one extra or a third each for two.
        bn::fixed_point tor_extra_floor(int n,const bn::fixed_point& at) const
        {
            bn::fixed_point d=at-_tor_origin;
            if(_tor_extras.size()<2)return _tor_origin-d;
            bn::fixed s=n?bn::fixed(-0.866):bn::fixed(0.866);
            return _tor_origin+bn::fixed_point(-d.x()/2-d.y()*s,d.x()*s-d.y()/2);
        }
        void tor_orbit_hits(int age,int extra=-1)
        {
            if(age<0 || age>=28 || !_tor_axe)return;
            bn::fixed_point at=tor_axe_floor(age);
            bn::fixed_point before=age?tor_axe_floor(age-1):at;
            if(extra>=0){at=tor_extra_floor(extra,at);before=tor_extra_floor(extra,before);}
            for(int sample=1;sample<=3;++sample)
            {
                bn::fixed_point p=before+(at-before)*sample/3;
                bool blocked=false;
                for(int ray=1;ray<=3;++ray)
                    if(_room.blocks_projectile(_tor_origin+(p-_tor_origin)*ray/3))blocked=true;
                if(blocked){++tor_art::probe.wall_blocks;continue;}
                for(enemy& e:_enemies)
                {
                    if(e.hp<=0 || e.spawn>0)continue;
                    int r=radius(e.kind)+6;bn::fixed_point delta=e.pos-p;
                    if(bn::abs(delta.x())>r || bn::abs(delta.y())>r)continue;
                    if(delta.x()*delta.x()+delta.y()*delta.y()<=r*r)tor_contact(e,true,p,extra);
                }
                for(auto& prop:_destructibles)if(prop.state==0 && dist2(p,prop.pos)<12*12)shatter_destructible(prop);
                for(auto& prop:_props)if(!prop.destroyed && (prop.hp>0 || prop.is_rune_switch) && dist2(p,prop.pos)<10*10)hit_arena_prop(prop);
                if(_chest && _chest->state==1 && dist2(p,_chest->pos)<14*14)open_chest();
            }
        }
        void update_tor_weapon(int age)
        {
            if(age<0)return;
            const auto& item=bn::sprite_items::tor_axe;
            int frame=tor_art::motion[_tor_direction][bn::min(age,38)][2];
            if(age==0)
            {
                _tor_origin=_pos;
                if(!fx_fits(item,1,decor_reserve_tiles,frame)){++tor_art::probe.fx_skipped;return;}
                bn::memory::copy(item.tiles_item().tiles_ref()[frame*16],16,tor_weapon_buffer[0]);
                bn::sprite_tiles_item tiles(bn::span<const bn::tile>(tor_weapon_buffer.data(),16),bn::bpp_mode::BPP_4);
                bn::sprite_item streamed(item.shape_size(),tiles,item.palette_item());
                _tor_axe=streamed.create_sprite_optional(0,0);
                if(_tor_axe){_tor_axe->set_camera(_camera);++tor_art::probe.releases;}
                // The extras show the same picture, so they take no tiles.
                _tor_extras.clear();
                for(int i=0;_tor_axe && i<_cards.projectiles;++i)
                {
                    if(bn::sprites::available_items_count()<=decor_reserve_sprites)break;
                    auto made=bn::sprite_ptr::create_optional(0,0,item.shape_size(),_tor_axe->tiles(),_tor_axe->palette());
                    if(!made)break;
                    made->set_camera(_camera);_tor_extras.push_back(bn::move(*made));++extra_probe.axes;
                }
            }
            if(!_tor_axe)return;
            bn::memory::copy(item.tiles_item().tiles_ref()[frame*16],16,tor_weapon_buffer[0]);
            bn::sprite_tiles_ptr tiles=_tor_axe->tiles();tiles.reload_tiles_ref();
            bn::fixed_point at=tor_axe_floor(age);_tor_axe->set_position(project(at,16));
            _tor_axe->set_z_order(depth_z(at)-2);
            tor_art::probe.behind=tor_art::motion[_tor_direction][bn::min(age,38)][3];
            tor_art::probe.x=at.x().data();tor_art::probe.y=at.y().data();
            if(age>=28)_tor_extras.clear();
            for(int i=0;i<_tor_extras.size();++i)
            {
                bn::fixed_point p=tor_extra_floor(i,at);_tor_extras[i].set_position(project(p,16));
                _tor_extras[i].set_z_order(depth_z(p)-2);
            }
            if(age==28){++tor_art::probe.catches;_fx.spawn(fx_kind::step_dust,_pos,false,1);}
            const bn::sprite_item* trail_items[]={&bn::sprite_items::tor_trail_0,&bn::sprite_items::tor_trail_1,&bn::sprite_items::tor_trail_2};
            int shown=0;
            for(int i=0;i<3;++i)
            {
                int past=age-i-1;
                if(age>=28 || past<0){_tor_trails[i].reset();continue;}
                const auto& trail=*trail_items[i];int old_frame=tor_art::motion[_tor_direction][past][2];
                if(!fx_fits(trail,1,decor_reserve_tiles,old_frame)){_tor_trails[i].reset();++tor_art::probe.fx_skipped;continue;}
                if(!_tor_trails[i])
                {
                    _tor_trails[i]=trail.create_sprite_optional(0,0,old_frame);
                    if(_tor_trails[i])
                    {
                        _tor_trails[i]->set_camera(_camera);
                        _tor_trails[i]->set_blending_enabled(true);
                    }
                }
                if(_tor_trails[i])
                {
                    if(auto old_tiles=trail.tiles_item().create_tiles_optional(old_frame))_tor_trails[i]->set_tiles(*old_tiles);
                    bn::fixed_point p=tor_axe_floor(past);_tor_trails[i]->set_position(project(p,16));
                    _tor_trails[i]->set_z_order(depth_z(p)-1);++shown;
                }
            }
            tor_art::probe.axe=1;tor_art::probe.trails=shown;
            tor_art::probe.peak_trails=bn::max(tor_art::probe.peak_trails,shown);
            tor_orbit_hits(age);
            for(int i=0;i<_tor_extras.size();++i)tor_orbit_hits(age,i);
        }
        void update_tor_swipe_fx()
        {
            int cut=_swing_stage-1;int age=_swing_tick-(_swing_stage==3?4:3);
            if(_swing_stage==4){cut=2;age=_tor_late?_swing_tick-1:5+_swing_tick;}
            if(_swing_tick<0 || age<0 || age>=9){_tor_fx.clear();tor_art::probe.fx=0;return;}
            int pose=combat_art::pose_at(age,tor_art::fx_ticks);int direction=tor_direction();
            int frame=cut*48+direction*6+pose;
            const bn::sprite_item* items[]={&bn::sprite_items::tor_swipe_0,&bn::sprite_items::tor_swipe_1};
            if(!fx_fits(*items[0],2,decor_reserve_tiles,frame))
            {_tor_fx.clear();++tor_art::probe.fx_skipped;tor_art::probe.fx=0;return;}
            while(_tor_fx.size()<2)
            {
                auto made=items[_tor_fx.size()]->create_sprite_optional(0,0,frame);
                if(!made){_tor_fx.clear();break;}
                made->set_camera(_camera);_tor_fx.push_back(bn::move(*made));
            }
            bn::fixed scale=1+bn::fixed(bn::min(_book.level(boon_id::wide_arc),2))/5;
            bn::fixed_point center=project(_pos,16)+bn::fixed_point(_attack_x*6,_attack_y*3);
            _slash_mat.set_scale(scale);_slash_mat.set_rotation_angle(0);_slash_mat.set_vertical_flip(false);
            for(int i=0;i<_tor_fx.size();++i)
            {
                if(auto tiles=items[i]->tiles_item().create_tiles_optional(frame))_tor_fx[i].set_tiles(*tiles);
                _tor_fx[i].set_position(center+bn::fixed_point(0,(i?16:-16)*scale));
                _tor_fx[i].set_z_order(depth_z(_pos)+(i?-2:1));
                if(scale>1){_tor_fx[i].set_affine_mat(_slash_mat);_tor_fx[i].set_double_size_mode(bn::sprite_double_size_mode::ENABLED);}
                else _tor_fx[i].remove_affine_mat();
            }
            tor_art::probe.fx=_tor_fx.size();
        }
        void update_tor_combat()
        {
            if(_motor.dash_started())
            {
                if(_swing_tick>=0)++tor_art::probe.cancels;
                clear_tor();cancel_combo();bn::sound_items::sfx_dash.play_optional(.5);
            }
            if(_tor_rest>0)--_tor_rest;
            if(_combo_window>0 && --_combo_window==0 && _swing_tick<0)_combo_stage=0;
            if((pressed(1)||pressed(4)) && _hp>0 && !_motor.dashing() &&
                    (!tor_spinning() || tor_age()>=31))_attack_queued=true;
            if(_attack_queued && _hp>0 && !_motor.dashing() && _swing_stage==3 && _swing_tick>=9)
                tor_begin_spin(_tor_extension<2);
            else if(_attack_queued && _hp>0 && !_motor.dashing() && _swing_tick<0 && _tor_rest==0)
            {
                _attack_x=_motor.face_x();_attack_y=_motor.face_y();
                if(_combo_stage==3)tor_begin_spin(true);
                else
                {
                    _combo_stage=_combo_stage>=1 && _combo_stage<3?_combo_stage+1:1;
                    _swing_stage=_combo_stage;_swing_tick=0;_attack_queued=false;_tor_extension=0;
                    ++_swing_id;++combo_probe.normals;++tor_art::probe.normals;
                    _combo_window=tor_art::normal_duration(_swing_stage)+14;
                    bn::sound_items::sfx_slash.play_optional(_swing_stage==3?.7:.55,_swing_stage==2?1.1:.9,0);
                }
            }
            if(_invuln>0)--_invuln;
            if(_hit_flash>0)--_hit_flash;
            int visual_stage=_swing_stage;
            if(_swing_stage==3 && _attack_queued && _swing_tick<9)
            {
                visual_stage=tor_art::launch_stage;
                if(_swing_tick>=5)++_tor_extension;
            }
            if(tor_spinning())
            {
                if(_tor_late)visual_stage=tor_art::late_stage;
                update_tor_weapon(tor_age());
            }
            else if(_swing_tick>=0)tor_normal_hits();
            update_tor_swipe_fx();
            bool blink=_invuln>0 && !_motor.dashing() && (_invuln/3)%2;
            _avatar.update(_motor,_tuning.dash_charges,_hit_flash>0,blink,_swing_tick,_attack_x,_attack_y,
                           -1,0,-1,-1,visual_stage);
            combat_probe.body_frame=_avatar.frame_index();combat_probe.hp=_hp;combat_probe.tick=_swing_tick;
            combat_probe.active=_swing_tick>=0;combat_probe.parts=_tor_fx.size();
            combo_probe.stage=_combo_stage;combo_probe.queued=_attack_queued;
            tor_art::probe.stage=_swing_stage;tor_art::probe.tick=_swing_tick;tor_art::probe.queued=_attack_queued;
            tor_art::probe.free_tiles=bn::sprite_tiles::available_tiles_count();
            tor_art::probe.min_free_tiles=bn::min(tor_art::probe.min_free_tiles,tor_art::probe.free_tiles);
            if(_swing_tick>=0)
            {
                int duration=tor_spinning()?39+(_tor_late?5:0):tor_art::normal_duration(_swing_stage);
                if(++_swing_tick>=duration)
                {
                    _swing_tick=-1;
                    if(_swing_stage==4)
                    {
                        _combo_stage=0;_combo_window=0;_tor_rest=6;
                        _tor_axe.reset();_tor_extras.clear();for(auto& sprite:_tor_trails)sprite.reset();_tor_fx.clear();
                        tor_art::probe.axe=0;tor_art::probe.trails=0;tor_art::probe.fx=0;
                    }
                }
            }
        }
