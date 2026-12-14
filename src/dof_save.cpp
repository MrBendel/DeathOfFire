#include "dof_save.h"

#include "bn_sram.h"
#include "bn_algorithm.h"

namespace dof
{

namespace
{
    constexpr char save_tag[8] = "DOFSAV1";

    bool tag_ok(const save_data& save)
    {
        for(int i = 0; i < 8; ++i)
        {
            if(save.tag[i] != save_tag[i])
            {
                return false;
            }
        }

        return true;
    }
}

int& upgrade_level(save_data& save, int index)
{
    switch(index)
    {
    case 0:
        return save.up_hp;

    case 1:
        return save.up_damage;

    default:
        return save.up_dash;
    }
}

int upgrade_cost(const save_data& save, int index)
{
    save_data copy = save;
    return hearth_upgrades[index].base_cost * (upgrade_level(copy, index) + 1);
}

save_data load_save()
{
    save_data save;
    bn::sram::read(save);

    if(! tag_ok(save))
    {
        save = save_data();

        for(int i = 0; i < 8; ++i)
        {
            save.tag[i] = save_tag[i];
        }

        bn::sram::write(save);
    }

    return save;
}

void store_save(const save_data& save)
{
    bn::sram::write(save);
}

}
