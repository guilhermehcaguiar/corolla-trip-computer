# ui/

OLED rendering with U8g2, PageManager and the six V1 pages. Renders
DashboardState snapshots only; never reads sensors or owns domain state.
Display sleep keeps acquisition running.

Implemented in S5. Empty at bootstrap.