#include"CollisionBox.hpp"

CollisionBox::CollisionBox(
	SDL_FPoint position, 
	float height, 
	float width, 
	CollisionLayer CoLayer,
	CallbackType callback
)
{
	rect = { position.x, position.y, width, height };
	layer = CoLayer;

	onCollisionCallback = callback;
}

CollisionBox::~CollisionBox()
{
	if (m_luaRef != LUA_NOREF && m_L != nullptr)
	{
		luaL_unref(m_L, LUA_REGISTRYINDEX, m_luaRef);
	}
}

void CollisionBox::setLuaRef(lua_State* L, int ref)
{
	m_L = L;
	m_luaRef = ref;
}

static CollisionBox* checkCollisionBox(lua_State* L, int index) {
	CollisionBox** boxPtr = (CollisionBox**)luaL_checkudata(L, index, "CollisionBox_mt");

	return *boxPtr;
}

int lua_CollisionBox_getLayer(lua_State* L) {
	CollisionBox* box = checkCollisionBox(L, 1);
	lua_pushinteger(L, (int)box->get_collisionLayer());
	return 1;
}

int lua_CollisionBox_destroy(lua_State* L) {
	CollisionBox* box = checkCollisionBox(L, 1);
	box->destoryBox();
	return 0;
}

int lua_CollisionBox_checkdestroy(lua_State* L) {
	CollisionBox* box = checkCollisionBox(L, 1);
	bool is_invalid = box->checkBoxDead();
	lua_pushboolean(L, is_invalid);

	return 1;
}

int lua_CollisionBox_getPosition(lua_State * L) {
	CollisionBox* box = checkCollisionBox(L, 1);
	SDL_FPoint pos = box->get_position();
	lua_pushnumber(L, pos.x);
	lua_pushnumber(L, pos.y);

	return 2; 
}

int lua_CollisionBox_setPosition(lua_State* L)
{
	CollisionBox* box = checkCollisionBox(L, 1);

	float x = (float)luaL_checknumber(L, 2);
	float y = (float)luaL_checknumber(L, 3);

	box->set_position({x,y});

	return 0;
}

static const struct luaL_Reg CollisionBox_methods[] = {
	{ "getLayer", lua_CollisionBox_getLayer },
	{ "destroy", lua_CollisionBox_destroy },
	{ "checkdestroy", lua_CollisionBox_checkdestroy },
	{ "getPosition", lua_CollisionBox_getPosition },
	{ "setPosition", lua_CollisionBox_setPosition },
	{ NULL, NULL }
};


void registerCollisionBox(lua_State* L) {
	luaL_newmetatable(L, "CollisionBox_mt");

	lua_pushvalue(L, -1);
	lua_setfield(L, -2, "__index"); 

	luaL_setfuncs(L, CollisionBox_methods, 0);

	lua_pop(L, 1); 
}