/*
	dom1ifid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM1IFID_H_PRIVATE
#define SLIM_DOM1IFID_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_DOM1_IF_DOMImplementation 256
#define SLIM_DOM1_IF_DocumentFragment 257
#define SLIM_DOM1_IF_Document 258
#define SLIM_DOM1_IF_Node 259
#define SLIM_DOM1_IF_NodeList 260
#define SLIM_DOM1_IF_NamedNodeMap 261
#define SLIM_DOM1_IF_CharacterData 262
#define SLIM_DOM1_IF_Attr 263
#define SLIM_DOM1_IF_Element 264
#define SLIM_DOM1_IF_Text 265
#define SLIM_DOM1_IF_Comment 266
#define SLIM_DOM1_IF_CDATASection 267
#define SLIM_DOM1_IF_DocumentType 268
#define SLIM_DOM1_IF_Notation 269
#define SLIM_DOM1_IF_Entity 270
#define SLIM_DOM1_IF_EntityReference 271
#define SLIM_DOM1_IF_ProcessingInstruction 272
#define SLIM_DOM1_IF_HTMLCollection 273
#define SLIM_DOM1_IF_HTMLOptionsCollection 274
#define SLIM_DOM1_IF_HTMLDocument 275
#define SLIM_DOM1_IF_HTMLElement 276
#define SLIM_DOM1_IF_HTMLHtmlElement 277
#define SLIM_DOM1_IF_HTMLHeadElement 278
#define SLIM_DOM1_IF_HTMLLinkElement 279
#define SLIM_DOM1_IF_HTMLTitleElement 280
#define SLIM_DOM1_IF_HTMLMetaElement 281
#define SLIM_DOM1_IF_HTMLBaseElement 282
#define SLIM_DOM1_IF_HTMLIsIndexElement 283
#define SLIM_DOM1_IF_HTMLStyleElement 284
#define SLIM_DOM1_IF_HTMLBodyElement 285
#define SLIM_DOM1_IF_HTMLFormElement 286
#define SLIM_DOM1_IF_HTMLSelectElement 287
#define SLIM_DOM1_IF_HTMLOptGroupElement 288
#define SLIM_DOM1_IF_HTMLOptionElement 289
#define SLIM_DOM1_IF_HTMLInputElement 290
#define SLIM_DOM1_IF_HTMLTextAreaElement 291
#define SLIM_DOM1_IF_HTMLButtonElement 292
#define SLIM_DOM1_IF_HTMLLabelElement 293
#define SLIM_DOM1_IF_HTMLFieldSetElement 294
#define SLIM_DOM1_IF_HTMLLegendElement 295
#define SLIM_DOM1_IF_HTMLUListElement 296
#define SLIM_DOM1_IF_HTMLOListElement 297
#define SLIM_DOM1_IF_HTMLDListElement 298
#define SLIM_DOM1_IF_HTMLDirectoryElement 299
#define SLIM_DOM1_IF_HTMLMenuElement 300
#define SLIM_DOM1_IF_HTMLLIElement 301
#define SLIM_DOM1_IF_HTMLBlockquoteElement 302
#define SLIM_DOM1_IF_HTMLDivElement 303
#define SLIM_DOM1_IF_HTMLParagraphElement 304
#define SLIM_DOM1_IF_HTMLHeadingElement 305
#define SLIM_DOM1_IF_HTMLQuoteElement 306
#define SLIM_DOM1_IF_HTMLPreElement 307
#define SLIM_DOM1_IF_HTMLBRElement 308
#define SLIM_DOM1_IF_HTMLBaseFontElement 309
#define SLIM_DOM1_IF_HTMLFontElement 310
#define SLIM_DOM1_IF_HTMLHRElement 311
#define SLIM_DOM1_IF_HTMLModElement 312
#define SLIM_DOM1_IF_HTMLAnchorElement 313
#define SLIM_DOM1_IF_HTMLImageElement 314
#define SLIM_DOM1_IF_HTMLObjectElement 315
#define SLIM_DOM1_IF_HTMLParamElement 316
#define SLIM_DOM1_IF_HTMLAppletElement 317
#ifdef SLIM_CONFIG_USE_HBBTV
#define SLIM_DOM1_IF_StreamEvent 318
#define SLIM_DOM1_IF_HTMLEmbedElement 319
#define SLIM_DOM1_IF_HTMLMapElement 320
#define SLIM_DOM1_IF_HTMLAreaElement 321
#define SLIM_DOM1_IF_HTMLScriptElement 322
#define SLIM_DOM1_IF_HTMLTableElement 323
#define SLIM_DOM1_IF_HTMLTableCaptionElement 324
#define SLIM_DOM1_IF_HTMLTableColElement 325
#define SLIM_DOM1_IF_HTMLTableSectionElement 326
#define SLIM_DOM1_IF_HTMLTableRowElement 327
#define SLIM_DOM1_IF_HTMLTableCellElement 328
#define SLIM_DOM1_IF_HTMLFrameSetElement 329
#define SLIM_DOM1_IF_HTMLFrameElement 330
#define SLIM_DOM1_IF_HTMLIFrameElement 331
#define SLIM_DOM1_IF_XMLDocument 332
#define SLIM_DOM1_IF_HTMLCanvasElement 333
#define SLIM_DOM1_IF_CanvasRenderingContext2D 334
#define SLIM_DOM1_IF_CanvasGradient 335
#define SLIM_DOM1_IF_CanvasPattern 336
#define SLIM_DOM1_IF_ImageData 337
#else /* SLIM_CONFIG_USE_HBBTV */
#define SLIM_DOM1_IF_HTMLEmbedElement 318
#define SLIM_DOM1_IF_HTMLMapElement 319
#define SLIM_DOM1_IF_HTMLAreaElement 320
#define SLIM_DOM1_IF_HTMLScriptElement 321
#define SLIM_DOM1_IF_HTMLTableElement 322
#define SLIM_DOM1_IF_HTMLTableCaptionElement 323
#define SLIM_DOM1_IF_HTMLTableColElement 324
#define SLIM_DOM1_IF_HTMLTableSectionElement 325
#define SLIM_DOM1_IF_HTMLTableRowElement 326
#define SLIM_DOM1_IF_HTMLTableCellElement 327
#define SLIM_DOM1_IF_HTMLFrameSetElement 328
#define SLIM_DOM1_IF_HTMLFrameElement 329
#define SLIM_DOM1_IF_HTMLIFrameElement 330
#define SLIM_DOM1_IF_XMLDocument 331
#define SLIM_DOM1_IF_HTMLCanvasElement 332
#define SLIM_DOM1_IF_CanvasRenderingContext2D 333
#define SLIM_DOM1_IF_CanvasGradient 334
#define SLIM_DOM1_IF_CanvasPattern 335
#define SLIM_DOM1_IF_ImageData 336
#endif /* SLIM_CONFIG_USE_HBBTV */

SLIM_END_C_LINKAGE
#endif
