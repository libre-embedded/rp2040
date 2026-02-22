#include "app.h"
#include "app/toggle.h"
#include "binary_info.h"

bi_decl(bi_program_name("uart"));
bi_decl(bi_program_description("COBS UART testing."));

int main(void)
{
    using namespace RP2040;

    static constexpr uint8_t led_pin = 25;
    app<ToggleApp<500, led_pin, 0>, ToggleApp<333, led_pin, 1>>();

    return 0;
}
