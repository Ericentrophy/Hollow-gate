#pragma once
// Rich hue-shifted dark-fantasy palette for The Hollow Gate.
// Shadows shift toward deep plum/indigo rather than pure black; highlights warm toward parchment/gold.

#include <raylib.h>

namespace hg::pal {

// Outlines & Ornate ARPG UI
inline constexpr Color outline   {0x19, 0x14, 0x22, 255}; // Hue-shifted deep plum-ink
inline constexpr Color uiInk     {0x15, 0x13, 0x1d, 242};
inline constexpr Color uiPanel   {0x1d, 0x1a, 0x26, 246};
inline constexpr Color uiBorder  {0x8c, 0x6f, 0x47, 255};
inline constexpr Color uiGoldLt  {0xe6, 0xbf, 0x6e, 255};
inline constexpr Color bone      {0xed, 0xe1, 0xc4, 255};
inline constexpr Color boneDim   {0xa9, 0x9c, 0x86, 255};
inline constexpr Color gold      {0xd9, 0xa3, 0x4e, 255};
inline constexpr Color amber     {0xff, 0xba, 0x52, 255};
inline constexpr Color amberGlow {0xff, 0x8c, 0x2b, 255};
inline constexpr Color jade      {0x6c, 0xb8, 0x99, 255};
inline constexpr Color frost     {0x7c, 0xcf, 0xf2, 255};
inline constexpr Color frostDk   {0x37, 0x6a, 0x9e, 255};
inline constexpr Color violet    {0xa9, 0x72, 0xe8, 255};
inline constexpr Color violetDk  {0x4b, 0x2c, 0x70, 255};
inline constexpr Color rust      {0xbd, 0x54, 0x42, 255};
inline constexpr Color crimson   {0xd1, 0x43, 0x43, 255};

// Hero (MC reference authority, hue-shifted)
inline constexpr Color hood       {0x36, 0x32, 0x3e, 255};
inline constexpr Color hoodLight  {0x52, 0x4d, 0x5c, 255};
inline constexpr Color hoodInner  {0x1b, 0x17, 0x24, 255};
inline constexpr Color hair       {0x61, 0x3b, 0x24, 255};
inline constexpr Color hairLight  {0x8c, 0x59, 0x34, 255};
inline constexpr Color skin       {0xe0, 0xaa, 0x7e, 255};
inline constexpr Color skinShade  {0xb5, 0x78, 0x54, 255};
inline constexpr Color eye        {0x2b, 0x16, 0x12, 255};
inline constexpr Color mask       {0x4d, 0x2a, 0x57, 255};
inline constexpr Color maskLight  {0x70, 0x42, 0x7d, 255};
inline constexpr Color vest       {0x40, 0x3e, 0x46, 255};
inline constexpr Color vestShade  {0x2b, 0x28, 0x32, 255};
inline constexpr Color shoulder   {0x7c, 0x7d, 0x8a, 255};
inline constexpr Color clasp      {0x87, 0x5a, 0x34, 255};
inline constexpr Color undershirt {0x42, 0x2a, 0x4c, 255};
inline constexpr Color wraps      {0x2e, 0x2a, 0x32, 255};
inline constexpr Color wrapBand   {0x66, 0x61, 0x6d, 255};
inline constexpr Color belt       {0x75, 0x4f, 0x2e, 255};
inline constexpr Color pouch      {0x91, 0x67, 0x3e, 255};
inline constexpr Color buckle     {0xc9, 0xad, 0x7b, 255};
inline constexpr Color trousers   {0x2d, 0x24, 0x22, 255};
inline constexpr Color trouserLt  {0x42, 0x36, 0x31, 255};
inline constexpr Color boots      {0x3d, 0x2a, 0x1f, 255};
inline constexpr Color bootShade  {0x24, 0x19, 0x15, 255};
inline constexpr Color sash       {0x70, 0x40, 0x8a, 255};
inline constexpr Color sashLight  {0x9b, 0x62, 0xb8, 255};

// Organic Lush Terrain & Architecture
inline constexpr Color grassDk    {0x2a, 0x3e, 0x33, 255};
inline constexpr Color grassA     {0x36, 0x4f, 0x3d, 255};
inline constexpr Color grassB     {0x44, 0x60, 0x45, 255};
inline constexpr Color grassHi    {0x57, 0x73, 0x4c, 255};
inline constexpr Color tallGrass  {0x63, 0x7d, 0x4b, 255};

inline constexpr Color dirtDk     {0x57, 0x3e, 0x2e, 255};
inline constexpr Color dirtA      {0x75, 0x56, 0x3f, 255};
inline constexpr Color dirtB      {0x8c, 0x68, 0x4c, 255};
inline constexpr Color dirtHi     {0xa1, 0x79, 0x57, 255};

inline constexpr Color stoneDk    {0x35, 0x36, 0x42, 255};
inline constexpr Color stoneA     {0x52, 0x54, 0x61, 255};
inline constexpr Color stoneB     {0x6b, 0x6e, 0x7a, 255};
inline constexpr Color stoneHi    {0x87, 0x8a, 0x96, 255};

inline constexpr Color waterDk    {0x1e, 0x39, 0x4f, 255};
inline constexpr Color waterA     {0x28, 0x4d, 0x66, 255};
inline constexpr Color waterB     {0x38, 0x68, 0x85, 255};
inline constexpr Color waterFoam  {0x7e, 0xb5, 0xcc, 255};

inline constexpr Color woodDark   {0x3e, 0x27, 0x1e, 255};
inline constexpr Color woodMid    {0x66, 0x44, 0x31, 255};
inline constexpr Color woodLight  {0x8a, 0x60, 0x43, 255};
inline constexpr Color woodHi     {0xad, 0x7b, 0x55, 255};

inline constexpr Color plasterDk  {0x8a, 0x7a, 0x69, 255};
inline constexpr Color plaster    {0xb3, 0xa2, 0x8d, 255};
inline constexpr Color plasterWm  {0xd1, 0xb9, 0x99, 255};
inline constexpr Color plasterHi  {0xe6, 0xd2, 0xb3, 255};

inline constexpr Color slateDk    {0x22, 0x23, 0x30, 255};
inline constexpr Color slateRoof  {0x33, 0x37, 0x47, 255};
inline constexpr Color slateLt    {0x47, 0x4d, 0x61, 255};
inline constexpr Color awningRed  {0x9e, 0x32, 0x32, 255};
inline constexpr Color awningHi   {0xc9, 0x49, 0x42, 255};

inline constexpr Color leafDeep   {0x1d, 0x2e, 0x27, 255};
inline constexpr Color leafDark   {0x29, 0x42, 0x33, 255};
inline constexpr Color leafMid    {0x3c, 0x5e, 0x40, 255};
inline constexpr Color leafLight  {0x58, 0x7d, 0x4b, 255};
inline constexpr Color leafTip    {0x77, 0x99, 0x54, 255};

inline constexpr Color iron       {0x3a, 0x3d, 0x4a, 255};

} // namespace hg::pal
