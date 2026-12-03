extends SceneTree
## Bullet-hell workload of devtools/bench/bench.py (workload id bullets, BENCH-14): a typical Godot bullet hell,
## node version only. Every bullet is an Area2D with a CollisionShape2D, a Sprite2D and a GDScript that moves it
## in _process (D-01); 85 are instanced per frame from one PackedScene and each is queue_free()d once it leaves the
## screen rect, so about 5,100 are alive in steady state (D-03, D-04). No pooling, no server-direct path.
##   godot --path misc/scene_bench_project --script <this file> --fixed-fps 60 --rendering-driver vulkan
##         --resolution 1920x1080 --audio-driver Dummy -- [--frames=F] [--warmup=W]
## Windowed (D-02): sprites draw, so the canvas renderer counts. Bullets are on layer 2 with mask 1 and are not
## monitorable, so they never pair with each other; one player Area2D on layer 1 keeps the hit-test path running.
## After W warm-up frames, F frames are measured: frame_ms is the wall time start to start, render_cpu_ms the
## viewport's measured render CPU time plus the frame setup CPU time, physics_ms the engine's physics process
## time; alive_min is the fewest bullets alive in the window (below 4,500 the run failed, it is never a number).
## Prints one BENCH line; BENCH_FAIL: <reason> on failure.

const SEED := 20261202
const PER_FRAME := 85
const MIN_ALIVE := 4500
const QUIT_MS := 500
const BULLET_SOURCE := "extends Area2D\nvar velocity := Vector2.ZERO\nvar limit := Rect2()\nfunc _process(delta: float) -> void:\n\tposition += velocity * delta\n\tif not limit.has_point(position):\n\t\tqueue_free()\n"

var _frames := 600
var _warmup := 120
var _frame := -1
var _quit_usec := 0  # set once the BENCH line is printed
var _last_usec := 0
var _vp: RID
var _scene: PackedScene
var _container: Node2D
var _rng := RandomNumberGenerator.new()
var _rect: Rect2
var _frame_ms: Array[float] = []
var _render_ms: Array[float] = []
var _physics_ms: Array[float] = []
var _alive_min := 1 << 30
var _window_start_unix := 0.0
var _window_end_unix := 0.0

# Allocation counts (bench builds only: the fork/alloc_count monitor exists).
var _counted := false
var _read_cost: Array[int] = [0, 0]
var _counts_before: Array[int] = []


func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--frames="):
			_frames = arg.get_slice("=", 1).to_int()
		elif arg.begins_with("--warmup="):
			_warmup = arg.get_slice("=", 1).to_int()
	_counted = Performance.has_custom_monitor(&"fork/alloc_count")
	if _counted:
		var first := _read_counts()
		var second := _read_counts()
		_read_cost = [second[0] - first[0], second[1] - first[1]]
	_rng.seed = SEED
	_rect = root.get_visible_rect()

	# The bullet scene, built in code (template_release cannot import a .tscn or a .png).
	var script := GDScript.new()
	script.source_code = BULLET_SOURCE
	script.reload()
	var image := Image.create_empty(8, 8, false, Image.FORMAT_RGBA8)
	image.fill(Color.WHITE)
	var template := Area2D.new()
	template.collision_layer = 2
	template.collision_mask = 1
	template.monitorable = false
	var shape := CollisionShape2D.new()
	var circle := CircleShape2D.new()
	circle.radius = 4.0
	shape.shape = circle
	var sprite := Sprite2D.new()
	sprite.texture = ImageTexture.create_from_image(image)
	for child: Node in [shape, sprite]:
		template.add_child(child)
		child.owner = template
	template.set_script(script)
	_scene = PackedScene.new()
	_scene.pack(template)
	template.free()

	var player := Area2D.new()
	player.collision_layer = 1
	player.collision_mask = 0
	player.monitoring = false
	player.position = Vector2(1600, 540)
	var player_shape := CollisionShape2D.new()
	var player_circle := CircleShape2D.new()
	player_circle.radius = 32.0
	player_shape.shape = player_circle
	player.add_child(player_shape)
	root.add_child(player)
	_container = Node2D.new()
	root.add_child(_container)
	_vp = root.get_viewport_rid()
	RenderingServer.viewport_set_measure_render_time(_vp, true)


func _in_window(p_frame: int) -> bool:
	return p_frame > _warmup and p_frame <= _warmup + _frames


func _process(_delta: float) -> bool:
	var now := Time.get_ticks_usec()
	_frame += 1
	if _quit_usec > 0:
		return now >= _quit_usec
	if _in_window(_frame):
		_frame_ms.append((now - _last_usec) / 1000.0)
		_physics_ms.append(Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0)
	_last_usec = now
	if _in_window(_frame - 1):  # the render times read now are the previous frame's
		_render_ms.append(RenderingServer.viewport_get_measured_render_time_cpu(_vp) + RenderingServer.get_frame_setup_time_cpu())
	if _counted and _frame == _warmup + 1:
		_counts_before = _read_counts()
	if _frame == _warmup + 1:
		_window_start_unix = Time.get_unix_time_from_system()
	if _frame == _warmup + _frames + 1:
		_finish()
		return false
	if _frame == _warmup + _frames:
		_window_end_unix = Time.get_unix_time_from_system()

	var speed := _rect.size.x + 32.0  # about 60 frames across the screen at the fixed 1/60 delta
	var limit := _rect.grow(16.0)
	for i in PER_FRAME:
		var bullet := _scene.instantiate()
		bullet.position = Vector2(-8.0, _rng.randf_range(_rect.position.y, _rect.end.y))
		bullet.set(&"velocity", Vector2(speed, 0.0))
		bullet.set(&"limit", limit)
		_container.add_child(bullet)
	if _frame == 0 and _container.get_child(0).get_script() == null:
		printerr("BENCH_FAIL: the bullet carries no script")
		quit(1)
		_quit_usec = now
		return true
	if _in_window(_frame):
		_alive_min = mini(_alive_min, _container.get_child_count())
	return false


func _finish() -> void:
	if _alive_min < MIN_ALIVE:
		printerr("BENCH_FAIL: alive_min=%d below %d" % [_alive_min, MIN_ALIVE])
		quit(1)
		_quit_usec = Time.get_ticks_usec()
		return
	var counts := ""
	if _counted:
		var after := _read_counts()
		counts = " allocs=%d reallocs=%d" % [after[0] - _counts_before[0] - _read_cost[0], after[1] - _counts_before[1] - _read_cost[1]]
	print("BENCH: workload=bullets frames=%d frame_ms_p50=%.4f frame_ms_p99=%.4f frame_ms_max=%.4f render_cpu_ms_p50=%.4f physics_ms_p50=%.4f alive_min=%d render_cpu_ms_sum=%.3f physics_ms_sum=%.3f window_start_unix=%.3f window_end_unix=%.3f%s" % [
		_frames, _pct(_frame_ms, 0.5), _pct(_frame_ms, 0.99), _frame_ms.max(), _pct(_render_ms, 0.5),
		_pct(_physics_ms, 0.5), _alive_min, _sum(_render_ms), _sum(_physics_ms), _window_start_unix, _window_end_unix,
		counts])
	# Freed before the tree ends, then QUIT_MS ms of empty frames: the process stays alive past the window end.
	_container.free()
	_quit_usec = Time.get_ticks_usec() + QUIT_MS * 1000


# Both totals, read back to back; two calls in a row give the cost of one read pair.
func _read_counts() -> Array[int]:
	return [Performance.get_custom_monitor(&"fork/alloc_count"), Performance.get_custom_monitor(&"fork/realloc_count")]


func _pct(p_values: Array[float], p_p: float) -> float:
	var sorted := p_values.duplicate()
	sorted.sort()
	return sorted[clampi(int(p_p * (sorted.size() - 1)), 0, sorted.size() - 1)]


func _sum(p_values: Array[float]) -> float:
	var total := 0.0
	for value in p_values:
		total += value
	return total
