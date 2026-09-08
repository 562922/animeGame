extends Node3D

const ASSET_ROOT := "res://../game/assets/"
var floor_state := {"floor": 1, "dungeon_room": 0, "boss_defeated": false, "quest_kills": 0}
var save_path := "user://first_floor_save.json"
var navigation_region: NavigationRegion3D

func _ready() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	_build_first_floor()
	_load_state()

func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_cancel"):
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED else Input.MOUSE_MODE_CAPTURED
	if event.is_action_pressed("ui_save"):
		_save_state()

func _build_first_floor() -> void:
	var ground := StaticBody3D.new()
	ground.name = "TownAndEasternRoad"
	add_child(ground)
	var mesh := MeshInstance3D.new()
	var plane := BoxMesh.new()
	plane.size = Vector3(100, 0.4, 90)
	mesh.mesh = plane
	mesh.position.y = -0.2
	ground.add_child(mesh)
	var material := StandardMaterial3D.new()
	material.albedo_color = Color("31534a")
	mesh.material_override = material
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(100, 0.4, 90)
	collision.shape = shape
	collision.position.y = -0.2
	ground.add_child(collision)

	navigation_region = NavigationRegion3D.new()
	navigation_region.name = "FloorOneNavigation"
	var navigation_mesh := NavigationMesh.new()
	navigation_mesh.vertices = PackedVector3Array([
		Vector3(-48, 0, -40), Vector3(48, 0, -40), Vector3(48, 0, 40), Vector3(-48, 0, 40)
	])
	navigation_mesh.add_polygon(PackedInt32Array([0, 1, 2, 3]))
	navigation_region.navigation_mesh = navigation_mesh
	add_child(navigation_region)

	_spawn_enemy("Road Warden", Vector3(14, 1, 24), 80, 22)
	_spawn_enemy("Frenzy Boar", Vector3(-10, 1, -8), 30, 10)
	_spawn_enemy("Little Nepent", Vector3(11, 1, -17), 20, 8)

func _spawn_enemy(enemy_name: String, spawn_position: Vector3, health: int, damage: int) -> void:
	var enemy := CharacterBody3D.new()
	enemy.name = enemy_name
	enemy.position = spawn_position
	enemy.set_script(load("res://scripts/enemy.gd"))
	enemy.max_hp = health
	enemy.attack_damage = damage
	add_child(enemy)

func _save_state() -> void:
	var file := FileAccess.open(save_path, FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(floor_state))

func _load_state() -> void:
	if not FileAccess.file_exists(save_path):
		return
	var file := FileAccess.open(save_path, FileAccess.READ)
	var parsed = JSON.parse_string(file.get_as_text())
	if parsed is Dictionary:
		floor_state.merge(parsed, true)
