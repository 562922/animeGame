extends CharacterBody3D

@export var walk_speed := 5.0
@export var sprint_speed := 9.0
@export var jump_velocity := 9.0
var state := "idle"
var stamina := 100.0
var hp := 100
var target: Node3D
var camera_pivot: Node3D

func _ready() -> void:
	camera_pivot = $CameraPivot
	add_to_group("player")

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		camera_pivot.rotate_y(-event.relative.x * 0.003)
		$CameraPivot/SpringArm3D/Camera3D.rotation.x = clamp($CameraPivot/SpringArm3D/Camera3D.rotation.x - event.relative.y * 0.003, -0.8, 0.6)
	if event.is_action_pressed("attack"):
		attack()
	if event.is_action_pressed("interact"):
		interact()

func _physics_process(delta: float) -> void:
	if not is_on_floor(): velocity.y -= get_gravity().length() * delta
	if Input.is_action_just_pressed("jump") and is_on_floor(): velocity.y = jump_velocity
	var input := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	var direction := (camera_pivot.global_transform.basis * Vector3(input.x, 0, input.y)).normalized()
	var sprinting := Input.is_action_pressed("sprint") and stamina > 0.0
	var speed := sprint_speed if sprinting else walk_speed
	stamina = clamp(stamina + (-20.0 if sprinting and direction else 30.0) * delta, 0.0, 100.0)
	if direction:
		velocity.x = direction.x * speed
		velocity.z = direction.z * speed
		state = "run" if not sprinting else "sprint"
		rotation.y = lerp_angle(rotation.y, atan2(-direction.x, -direction.z), delta * 10.0)
	else:
		velocity.x = move_toward(velocity.x, 0, walk_speed * 8.0 * delta)
		velocity.z = move_toward(velocity.z, 0, walk_speed * 8.0 * delta)
		state = "idle"
	move_and_slide()

func receive_damage(amount: int) -> void:
	hp = max(0, hp - amount)
	if hp == 0:
		state = "dead"
		velocity = Vector3.ZERO

func attack() -> void:
	state = "attack"
	var candidates := get_tree().get_nodes_in_group("enemies")
	var nearest: Node3D
	var nearest_distance := 4.0
	for candidate in candidates:
		var distance := global_position.distance_to(candidate.global_position)
		if distance <= nearest_distance:
			nearest = candidate
			nearest_distance = distance
	if nearest and nearest.has_method("take_damage"):
		nearest.take_damage(24)

func interact() -> void:
	var nearest := get_tree().get_first_node_in_group("interactable")
	if nearest and global_position.distance_to(nearest.global_position) < 4.0 and nearest.has_method("interact"):
		nearest.interact(self)
