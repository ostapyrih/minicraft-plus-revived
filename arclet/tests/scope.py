"""Reviewable scope for the pinned single-player gameplay parity inventory.
Render/OS exclusions are not counted as either wins or misses. A mixed method stays in.
"""
import re
def classify(s):
    c,m=s.split('#',1);name=m.split('(')[0]
    # Keep mixed high-level game decisions before identifying SDK substitutes.
    if s=='minicraft.entity.mob.Player#render(Screen)':return 'game','walk phase and facing decisions'
    if s=='minicraft.core.Renderer#renderLevel()':return 'game','camera/follow and draw-order decisions'
    if c=='minicraft.gfx.SpriteAnimation' and name in ('getCurrentFrame','getFrame','refreshAnimation','refreshAnimations'):return 'game','animation selection/timing, not rasterization'
    if c=='minicraft.level.Level' and name=='sortAndRender':return 'game','ordering entities, not only drawing'
    if c.startswith('minicraft.screen.') and re.search(r'(CraftingDisplay|QuestsDisplay|AchievementsDisplay|InventoryDisplay|ContainerDisplay|TutorialDisplay)',c):
        if not (name.startswith(('render','draw')) or name in ('getMenu','makeMenu','createMenu','doScroll')):
            return 'game','player choice/quest/inventory controller; retain mixed UI+game methods'
    if c.startswith('minicraft.core.io.') and any(c.startswith('minicraft.core.io.'+k) for k in ('InputHandler','FileHandler','ClipboardHandler','Sound','Localization')):
        return 'sdk','input/audio/system file/text adapters'
    if c in ('minicraft.saveload.Save','minicraft.saveload.Load','minicraft.saveload.LegacyLoad') and name in ('loadFile','loadFromFile','writeFile','writeToFile','writeJSONToFile'):return 'sdk','raw byte transport; semantic world/player/inventory persistence remains in'
    if c=='minicraft.level.Structure' and name=='draw':return 'game','places blocks in the level, not graphics'
    if name.startswith('render') or c.startswith(('minicraft.core.Renderer','minicraft.gfx.','minicraft.entity.particle.')) or name in ('compileMobSpriteAnimations','compileSpriteList','getSpriteName','updateSprite','updateFullscreen'):
        return 'sdk','graphics/particles/window backend or artwork adapter'
    if c.startswith(('minicraft.screen.',)):return 'sdk','desktop menu layout/input replaced by game_ui'
    if c.startswith(('minicraft.level.','minicraft.entity.','minicraft.item.','minicraft.util.Simplex','minicraft.saveload.','minicraft.core.World','minicraft.core.Updater','minicraft.util.Quest','minicraft.util.Achievement','minicraft.util.AdvancementElement','minicraft.util.TutorialElement','minicraft.core.io.Settings')):
        return 'game','game rules, configuration, world or semantic persistence'
    return 'outside','desktop entry point, network/multiplayer, logging or ancillary client utility'

