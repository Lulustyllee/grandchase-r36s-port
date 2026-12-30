#!/usr/bin/env python3
"""Progressao/recompensas offline: missoes diarias, Growth Mission, Attendance, VIP, Gacha, loja de pontos, ranker reward.
Fontes: DailyQuest.lua GrowthMission.lua NewAttendanceMission.lua VipFinalReward.lua GachaItemList.stg gachaList.lua PointItem.stg
Saida: converted/progress/*.txt. Ver docs/sistemas.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
H = '# gerado por tools/progress_export.py\n'
S.emit('progress', 'daily_quest.txt', H + '# quest: ID OwnerType(0 char,1 conta) StartLevel StartDate CycleMin StringID SubQuest={tipo(0 jogar modo,1 limpar modo),id}', [('DailyQuest.lua', 'DailyQuestInfo', {'tag': 'quest'}), ('DailyQuest.lua', 'DailySubQuestInfo', {'tag': 'sub'})])
S.emit('progress', 'growth_mission.txt', H + '# missoes de crescimento encadeadas (PrevID): Type Param0 RewardVP RewardItem', [('GrowthMission.lua', 'GrowthMission', {'tag': 'growth'})])
S.emit('progress', 'attendance.txt', H + '# calendario de presenca: Day RewardItemID Count Period', [('NewAttendanceMission.lua', 'NewAttendance', {'tag': 'att'}), ('NewAttendanceMission.lua', 'EventAttendance_GrowthSupport', {'tag': 'att_growth'}), ('NewAttendanceMission.lua', 'EventAttendance_NewYear', {'tag': 'att_newyear'})])
S.emit('progress', 'vip.txt', H + '# VIP_FINAL_REWARD {semana,item,qtd}', [('VipFinalReward.lua', 'VIP_FINAL_REWARD', {'tag': 'vip'})])
S.emit('progress', 'gacha.txt', H + '# GachaList {item,indice}; GachaBuyList {ID,ItemList}; gachaList', [('GachaItemList.stg', 'GachaList', {'tag': 'gacha'}), ('GachaItemList.stg', 'GachaBuyList', {'tag': 'gacha_buy'}), ('gachaList.lua', 'gachaList', {'tag': 'gachalist'})])
S.emit('progress', 'point_shop.txt', H + '# POINT_ITEM: ITEM_GOODSID POINT_PRICE ITEM_TYPE_VALUE', [('PointItem.stg', 'POINT_ITEM', {'tag': 'point_item'})])
