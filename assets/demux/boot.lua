-- Viewport config
-- The original ran in an 800x600 window showing a 168x126 px world view
-- (non-integer scale). The port keeps the same world view at an exact 5x:
-- 168x126 * 5 = 840x630.
windowWidth = 840
windowHeight = 630
orthoScale = 5

-- World generation seed. 0 = new random seed every run (as in the original);
-- any other value always generates the same world.
seed = 0
