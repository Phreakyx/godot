# Pins the order of _notification() calls along a script chain (base first,
# derived first when reversed), and that a chain with no _notification() prints
# nothing. The fork's FORK_BACKEND_GDSCRIPT_NOTIFY early-out must not change it.

const WHAT = 4242

class Base:
	func _notification(what: int) -> void:
		if what == WHAT:
			print("base ", what)

class Derived extends Base:
	func _notification(what: int) -> void:
		if what == WHAT:
			print("derived ", what)

class Plain:
	func nothing() -> void:
		pass

class DerivedOnly extends Plain:
	func _notification(what: int) -> void:
		if what == WHAT:
			print("derived only ", what)

func test():
	var objects := {
		"Base": Base.new(),
		"Derived": Derived.new(),
		"DerivedOnly": DerivedOnly.new(),
		"Plain": Plain.new(),
	}
	for label: String in objects:
		for reversed: bool in [false, true]:
			print("--- ", label, " reversed=", reversed)
			var object: Object = objects[label]
			object.notification(WHAT, reversed)
