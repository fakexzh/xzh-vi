# XZH VI menu structure

## Global behavior
- F4 is the single permanent menu open/close key.
- The menu is closed by default and draws nothing while closed.
- F4 opens the Home page; F4 or Escape closes the menu.
- Arrow keys navigate; Enter activates; Backspace returns to the previous page.
- While open, menu navigation keys are blocked from reaching the game.
- Keyboard callbacks only update menu state. Game-facing work stays on the script fiber.

## Menu tree
- Home
  - Multiplayer
    - Host Session
    - Join Session
    - Players
  - Host Session
    - Create Session
    - Maximum Players (2-8)
  - Join Session
    - Enter Invite Code
    - Join Session
  - Players
    - Refresh Player List
  - Settings
    - Menu Scale
    - Control Hints
    - F4 Menu Key (reserved)
  - Diagnostics
    - Runtime Information
  - Close Menu

## Implementation boundary
This milestone implements the in-game menu shell, navigation, local UI settings, and runtime diagnostics display. Host creation, invite-code entry, joining, remote player lists, and live session state are deliberately marked as pending until the transport/session milestones exist. The menu must not pretend a connection succeeded or perform game-state synchronization.
