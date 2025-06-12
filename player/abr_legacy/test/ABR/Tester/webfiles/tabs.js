function tab_func() {
  var tabs = $('.tabs');
 
  $(tabs).wrapInner('<ul class="jxtabs-pages" />');
  $(tabs).prepend('<ul class="jxtabs-nav"></ul>');
 
  var is_first = 1;
  $('ul.jxtabs-pages li', tabs).each(function(){
    var id = $(this).attr('id');
	var title = $(this).attr('title');
	var image_tag = '<img src="view/close.png" alt="Close" onclick="destroy_session(' + "'" + title + "'" + ')"/>';
	if (is_first == 1) {
	  image_tag = '';
	  is_first = 0;
	}
	$('ul.jxtabs-nav', tabs).append('<li>' + image_tag + '<a href="#'+id+'">'+title+'</a></li>')
  });
 
  var hash = location.hash;
 
  var elements = [];
    $('ul.jxtabs-nav li a', tabs).each(function(){
     elements.push($(this).attr('href'));
  });
 
  var arrData = elements.toString();
 
  if (arrData.indexOf(hash) == -1) {
   hash = $('ul.jxtabs-pages li:first', tabs).attr('id')
  }
 
  if (!hash) {
   hash = $('ul.jxtabs-pages li:first', tabs).attr('id')
  }

  $('ul.jxtabs-nav li a[href$="'+hash+'"]', tabs).parent('li').addClass('active-tab');
  $('ul.jxtabs-pages li', tabs).hide();
  
  if (hash.indexOf('#') == -1) {
    $('ul.jxtabs-pages li#'+hash+'', tabs).fadeIn();
  } else {
    $('ul.jxtabs-pages li'+hash+'', tabs).fadeIn();
  }
 
  $('ul.jxtabs-nav li a', tabs).click(function(event) {
	event.preventDefault();
    var alink = $(this).attr('href');
	window.location.hash = alink;
	$('.active-tab', tabs).removeClass('active-tab');
	$(this).parent('li').addClass('active-tab');
    $('ul.jxtabs-pages li', tabs).hide();
	$('ul.jxtabs-pages li'+alink+'', tabs).fadeIn();
  }); 
}
