#include "game.h"

/* 5:b633 - Tell the player how a battle has ended. `sunk` has the ..._SHIP_SUNK flags of the
 * flagships, `escapes` the flags of ship_escapes for those that have left, and `result` is one of
 * the ..._FLEET_LOST numbers. The caller has put the names into the report_... variables. */
void naval_report_show(uint16_t sunk, uint16_t escapes, uint16_t result)
{
    uint16_t part;

    keys_clear();
    switch (sunk) {
    case 0:
        report_words[6] = "";
        break;
    case 1:
        report_words[6] = "The Sea and War Gods frown, and your\nflagship sinks beneath you.\n\n";
        break;
    case 2:
        report_words[6] = "Neptune and Mars smile, and you destroy the enemy\nflagship, sending your foes to a watery death.\n\n";
        break;
    case 3:
        report_words[6] = "Such commanders lead these fleets, that Neptune calls\nthem both to his underwater realm.\n\n";
        break;
    }
    if (escapes == 8)
        report_words[6] = "The enemy admiral, recognizing your superiority,\nflees for the safety of his home port.\n\n";
    switch (result) {
    case 1:
        report_words[7] = sunk & 1 ? "With the sinking of the flagship, your sailors lose\nheart and the Roman fleet is defeated."
            : "Alas, your ship duel was with the witless commander\nof the enemy fleet, and his more competent mates\nhave swept the seas clean of Roman vessels.";
        if (escapes == 8)
            report_words[7] = "In spite of their admiral's cowardly flight,\nthe enemy fleet overwhelms your ships.";
        break;
    case 2:
        campaign_counts.sea_battles_won++;
        report_words[7] = sunk & 1 ? "In spite of their admiral's bath,\nyour fleet prevails."
            : "The enemy force is disheartened when their leader\nis sent to Neptune's locker without a sword, and\nyour ships make quick work of them.";
        if (escapes == 8)
            report_words[7] = "Their leader's flight from battle disheartens\nthe enemy, and your brave crews destroy them easily.";
        break;
    case 3:
        report_words[7] = "The fleets fight until sunset, when the last two\nvessels sink, together forever in a deadly embrace.";
        break;
    case 4:
        report_words[7] = "You retreat to safety with your remaining ships.";
        break;
    }
    visible_screen.clip.bottom = hidden_screen.clip.bottom = draw_target.clip.bottom = 199;
    font = normal_font;
    strcpy(file_buffer, report_words[0]);
    for (part = 1; part < 8; part++)
        strcat(file_buffer, report_words[part]);
    message_show(file_buffer);
}

/* 5:c29d - Let the player choose the type of the Roman flagship. There is only a menu if the fleet
 * has several types. Returns the type, or NONE if the player gives up. For a fleet without ships,
 * which should never fight, the original returns an unrelated number, this one NONE. */
uint8_t flagship_choose(uint8_t fleet)
{
    uint8_t type;
    uint16_t item, count;
    uint8_t types[3];

    item = count = 0;
    for (type = 0; type < 3; type++)
        if (fleets[fleet].ships[type]) {
            types[count] = type;
            flagship_items[count].text = ship_type_names[type];
            flagship_items[count].hotkey = ship_type_keys[type];
            count++;
        }
    flagship_menu.item_count = count;
    if (count > 1) {
        flagship_menu.area.bottom = count == 2 ? 118 : 130;
        menu_draw(&flagship_menu, 2);
        item = menu_choose(&flagship_menu, 0);
        if (item == 0xff)
            return 0xff;
    }
    return types[item];
}
