#include "../../src/port/ui/input.hpp"

namespace partyboard::ui::input {

void handle_event(const SDL_Event &) noexcept {}
void register_input_layer() noexcept {}
void unregister_input_layer() noexcept {}
void update_input() noexcept {}
void reset_input_state() noexcept {}
void sync_input_block() noexcept {}
void release_input_block() noexcept {}

} // namespace partyboard::ui::input
