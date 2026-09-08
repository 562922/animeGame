extends CharacterBody3D

@export var max_hp := 60
@export var attack_damage := 8
@export var detection_range := 18.0
@export var attack_range := 2.5
var hp := 60
var state := "idle"
var attack_cooldown := 0.0
var player: Node3D
var navigation_agent: NavigationAgent3D

func _ready() -> void:
	hp = max_hp
	add_to_group("enemies")
	navigation_agent = NavigationAgent3D.new()
	navigation_agent.path_height_offset = 0.0
	navigation_agent.path_desired_distance = 1.0
	navigation_agent.target_desired_distance = attack_range
	add_child(navigation_agent)

func _physics_process(delta: float) -> void:
	attack_cooldown = max(0.0, attack_cooldown - delta)
	player = get_tree().get_first_node_in_group("player")
	if not player:
		return
	var distance := global_position.distance_to(player.global_position)
	if distance > detection_range:
		state = "idle"
		velocity = Vector3.ZERO
	elif distance > attack_range:
		state = "chase"
		navigation_agent.target_position = player.global_position
		var next_position := navigation_agent.get_next_path_position()
		var direction := global_position.direction_to(next_position)
		velocity = direction * 2.4
		move_and_slide()
	else:
		state = "attack"
		velocity = Vector3.ZERO
		if attack_cooldown == 0.0 and player.has_method("receive_damage"):
			player.receive_damage(attack_damage)
			attack_cooldown = 1.2

func take_damage(amount: int) -> void:
	hp = max(0, hp - amount)
	state = "stagger"
	if hp == 0:
		state = "dead"
		queue_free()
